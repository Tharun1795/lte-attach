/**
 * @file    emm_handler.h
 * @brief   EMM (EPS Mobility Management) layer interface
 * @details Implements NAS EMM procedures per 3GPP TS 24.301
 *          Handles: Attach, Authentication, Security Mode, Identity
 */

#ifndef EMM_HANDLER_H
#define EMM_HANDLER_H

#include "lte_common.h"

/*============================================================================
 *  EMM NAS PDU STRUCTURES (TS 24.301 Section 8.2)
 *==========================================================================*/

/** NAS Message Header - common to all NAS messages */
typedef struct {
    uint8_t         security_header_type; /* 0=plain, 1=integrity, 2=ciphered+integrity */
    uint8_t         protocol_discriminator; /* 7=EMM, 2=ESM */
    emm_msg_type_t  message_type;
    uint8_t         sequence_number;
    uint32_t        mac;                  /* Message Authentication Code */
} nas_header_t;

/** Attach Request (TS 24.301 Section 8.2.4) */
typedef struct {
    nas_header_t            header;
    eps_attach_type_t       attach_type;
    char                    imsi[MAX_IMSI_LEN];
    guti_t                  old_guti;
    bool                    old_guti_valid;
    ue_network_capability_t ue_capability;
    uint8_t                 esm_container[256]; /* Piggybacked ESM msg */
    uint16_t                esm_container_len;
    tai_t                   last_visited_tai;
    uint8_t                 drx_param;
} emm_attach_request_t;

/** Attach Accept (TS 24.301 Section 8.2.1) */
typedef struct {
    nas_header_t    header;
    uint8_t         eps_attach_result;
    uint8_t         t3412_value;          /* Periodic TAU timer (minutes) */
    tai_t           tai_list[MAX_TAI_LIST];
    uint8_t         tai_list_count;
    guti_t          guti;
    bool            guti_present;
    uint8_t         esm_container[256];
    uint16_t        esm_container_len;
} emm_attach_accept_t;

/** Attach Complete (TS 24.301 Section 8.2.2) */
typedef struct {
    nas_header_t    header;
    uint8_t         esm_container[256];   /* Activate Default Bearer Accept */
    uint16_t        esm_container_len;
} emm_attach_complete_t;

/** Authentication Request (TS 24.301 Section 8.2.7) */
typedef struct {
    nas_header_t    header;
    uint8_t         nas_key_set_id;       /* KSI for KASME */
    uint8_t         rand[AUTH_RAND_LEN];  /* Random challenge */
    uint8_t         autn[AUTH_AUTN_LEN];  /* Auth token */
} emm_auth_request_t;

/** Authentication Response (TS 24.301 Section 8.2.8) */
typedef struct {
    nas_header_t    header;
    uint8_t         res[AUTH_RES_LEN];    /* Response to challenge */
    uint8_t         res_len;
} emm_auth_response_t;

/** Security Mode Command (TS 24.301 Section 8.2.20) */
typedef struct {
    nas_header_t        header;
    nas_cipher_algo_t   selected_cipher;
    nas_integrity_algo_t selected_integrity;
    uint8_t             nas_key_set_id;
    ue_network_capability_t replayed_ue_capability;
} emm_security_mode_cmd_t;

/** Security Mode Complete (TS 24.301 Section 8.2.21) */
typedef struct {
    nas_header_t    header;
    /* IMEISV may be included */
    char            imeisv[18];
    bool            imeisv_present;
} emm_security_mode_complete_t;

/*============================================================================
 *  EMM LAYER API - UE SIDE
 *==========================================================================*/

/**
 * @brief  Build and send Attach Request (UE → MME)
 * @param  ctx  UE context
 * @return LTE_SUCCESS or error code
 */
int emm_build_attach_request(ue_context_t *ctx, emm_attach_request_t *msg);

/**
 * @brief  Process Authentication Request and generate Response
 * @param  ctx       UE context
 * @param  auth_req  Received Authentication Request
 * @param  auth_rsp  Output Authentication Response
 * @return LTE_SUCCESS or error code
 */
int emm_process_auth_request(ue_context_t *ctx,
                              emm_auth_request_t *auth_req,
                              emm_auth_response_t *auth_rsp);

/**
 * @brief  Process Security Mode Command and generate Complete
 * @param  ctx       UE context
 * @param  smc       Received Security Mode Command
 * @param  smc_cmp   Output Security Mode Complete
 * @return LTE_SUCCESS or error code
 */
int emm_process_security_mode_cmd(ue_context_t *ctx,
                                   emm_security_mode_cmd_t *smc,
                                   emm_security_mode_complete_t *smc_cmp);

/**
 * @brief  Process Attach Accept from MME
 * @param  ctx     UE context
 * @param  accept  Received Attach Accept
 * @return LTE_SUCCESS or error code
 */
int emm_process_attach_accept(ue_context_t *ctx,
                               emm_attach_accept_t *accept);

/**
 * @brief  Build Attach Complete (UE → MME)
 * @param  ctx  UE context
 * @param  msg  Output Attach Complete message
 * @return LTE_SUCCESS or error code
 */
int emm_build_attach_complete(ue_context_t *ctx,
                               emm_attach_complete_t *msg);

/**
 * @brief  Update EMM state machine
 * @param  ctx        UE context
 * @param  new_state  Target state
 */
void emm_set_state(ue_context_t *ctx, emm_state_t new_state);

#endif /* EMM_HANDLER_H */
