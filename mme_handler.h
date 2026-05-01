/**
 * @file    mme_handler.h
 * @brief   MME (Mobility Management Entity) simulation interface
 * @details Simulates MME-side processing for educational purposes
 *          Covers: S6a (HSS), S11 (SGW), S5 (PGW) interface simulation
 */

#ifndef MME_HANDLER_H
#define MME_HANDLER_H

#include "lte_common.h"
#include "emm_handler.h"
#include "esm_handler.h"

/*============================================================================
 *  MME CONTEXT
 *==========================================================================*/

/** Simulated HSS subscriber data */
typedef struct {
    char        imsi[MAX_IMSI_LEN];
    uint8_t     auth_key[16];           /* K - subscriber key */
    uint8_t     opc[16];                /* OPc - operator variant */
    uint64_t    sqn;                    /* Sequence number */
    apn_t       default_apn;
    uint8_t     max_bandwidth_ul;       /* Category-based */
    uint8_t     max_bandwidth_dl;
    bool        subscription_valid;
} hss_subscriber_t;

/** MME context block */
typedef struct {
    plmn_id_t           serving_plmn;
    uint16_t            mme_group_id;
    uint8_t             mme_code;
    uint32_t            next_m_tmsi;

    /* Simulated HSS database */
    hss_subscriber_t    hss_db;

    /* Currently active UE */
    ue_context_t        *ue_ctx;

    /* S11 tunnel info (MME ↔ SGW) */
    uint32_t            sgw_s11_teid;
    uint32_t            mme_s11_teid;

    /* S1-AP info (MME ↔ eNB) */
    uint32_t            mme_ue_s1ap_id;
    uint32_t            enb_ue_s1ap_id;
} mme_context_t;

/*============================================================================
 *  MME API - Network Side
 *==========================================================================*/

/**
 * @brief  Initialise MME context with PLMN and HSS data
 * @param  mme  MME context to initialise
 */
void mme_init(mme_context_t *mme);

/**
 * @brief  Process received Attach Request at MME
 * @param  mme   MME context
 * @param  req   Attach Request from UE
 * @return LTE_SUCCESS or error code
 */
int mme_process_attach_request(mme_context_t *mme,
                                emm_attach_request_t *req);

/**
 * @brief  MME generates Authentication Request (via S6a to HSS)
 * @param  mme       MME context
 * @param  auth_req  Output Authentication Request
 * @return LTE_SUCCESS or error code
 */
int mme_generate_auth_request(mme_context_t *mme,
                               emm_auth_request_t *auth_req);

/**
 * @brief  MME validates Authentication Response
 * @param  mme       MME context
 * @param  auth_rsp  Received Authentication Response
 * @return LTE_SUCCESS if valid, LTE_FAILURE if auth fails
 */
int mme_validate_auth_response(mme_context_t *mme,
                                emm_auth_response_t *auth_rsp);

/**
 * @brief  MME generates NAS Security Mode Command
 * @param  mme  MME context
 * @param  smc  Output Security Mode Command
 * @return LTE_SUCCESS or error code
 */
int mme_generate_security_mode_cmd(mme_context_t *mme,
                                    emm_security_mode_cmd_t *smc);

/**
 * @brief  MME processes Security Mode Complete
 * @param  mme      MME context
 * @param  smc_cmp  Received Security Mode Complete
 * @return LTE_SUCCESS or error code
 */
int mme_process_security_mode_complete(mme_context_t *mme,
                                        emm_security_mode_complete_t *smc_cmp);

/**
 * @brief  MME creates session via S11 (SGW) and S5 (PGW)
 * @param  mme  MME context
 * @return LTE_SUCCESS or error code
 */
int mme_create_session(mme_context_t *mme);

/**
 * @brief  MME builds Attach Accept with bearer info
 * @param  mme     MME context
 * @param  accept  Output Attach Accept message
 * @return LTE_SUCCESS or error code
 */
int mme_build_attach_accept(mme_context_t *mme,
                              emm_attach_accept_t *accept);

/**
 * @brief  MME processes Attach Complete
 * @param  mme      MME context
 * @param  complete Received Attach Complete
 * @return LTE_SUCCESS or error code
 */
int mme_process_attach_complete(mme_context_t *mme,
                                 emm_attach_complete_t *complete);

/**
 * @brief  Allocate GUTI for UE
 * @param  mme  MME context
 * @param  guti Output GUTI
 */
void mme_allocate_guti(mme_context_t *mme, guti_t *guti);

#endif /* MME_HANDLER_H */
