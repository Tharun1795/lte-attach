/**
 * @file    lte_common.h
 * @brief   Common type definitions for LTE protocol stack
 * @details Maps to 3GPP TS 24.301 and TS 36.331 common types
 *
 * Copyright (c) 2026 - LTE Attach Flow Simulator
 * For educational purposes - demonstrates industry code structure
 */

#ifndef LTE_COMMON_H
#define LTE_COMMON_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

/*============================================================================
 *  MACRO DEFINITIONS
 *==========================================================================*/

#define LTE_SUCCESS             0
#define LTE_FAILURE            -1
#define LTE_TIMEOUT            -2
#define LTE_INVALID_PARAM      -3

#define MAX_IMSI_LEN           16
#define MAX_APN_LEN            64
#define MAX_PLMN_LEN            6
#define MAX_PDN_ADDR_LEN       16
#define MAX_BEARER_ID          11
#define MAX_TAI_LIST            5
#define KASME_LEN              32
#define NAS_KEY_LEN            16
#define AUTH_RES_LEN           16
#define AUTH_RAND_LEN          16
#define AUTH_AUTN_LEN          16
#define GUTI_LEN               10

/* Logging macros - industry standard colour coded logs */
#define LOG_INFO(fmt, ...)  \
    printf("\033[32m[INFO ] [%s:%d] " fmt "\033[0m\n", __func__, __LINE__, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)  \
    printf("\033[33m[WARN ] [%s:%d] " fmt "\033[0m\n", __func__, __LINE__, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) \
    printf("\033[31m[ERROR] [%s:%d] " fmt "\033[0m\n", __func__, __LINE__, ##__VA_ARGS__)
#define LOG_DEBUG(fmt, ...) \
    printf("\033[36m[DEBUG] [%s:%d] " fmt "\033[0m\n", __func__, __LINE__, ##__VA_ARGS__)
#define LOG_NAS(fmt, ...)   \
    printf("\033[35m[NAS  ] " fmt "\033[0m\n", ##__VA_ARGS__)
#define LOG_RRC(fmt, ...)   \
    printf("\033[34m[RRC  ] " fmt "\033[0m\n", ##__VA_ARGS__)
#define LOG_MME(fmt, ...)   \
    printf("\033[33m[MME  ] " fmt "\033[0m\n", ##__VA_ARGS__)
#define LOG_ESM(fmt, ...)   \
    printf("\033[37m[ESM  ] " fmt "\033[0m\n", ##__VA_ARGS__)

#define LOG_SEPARATOR() \
    printf("═══════════════════════════════════════════════════════════════\n")
#define LOG_ARROW_RIGHT(src, dst, msg) \
    printf("  %s ──────────────────────────────────▶ %s : %s\n", src, dst, msg)
#define LOG_ARROW_LEFT(src, dst, msg) \
    printf("  %s ◀────────────────────────────────── %s : %s\n", src, dst, msg)

/*============================================================================
 *  ENUMERATIONS (3GPP TS 24.301 Section 9.9.3)
 *==========================================================================*/

/** EPS Mobility Management (EMM) message types - TS 24.301 Table 9.8.1 */
typedef enum {
    EMM_ATTACH_REQUEST           = 0x41,
    EMM_ATTACH_ACCEPT            = 0x42,
    EMM_ATTACH_COMPLETE          = 0x43,
    EMM_ATTACH_REJECT            = 0x44,
    EMM_DETACH_REQUEST           = 0x45,
    EMM_DETACH_ACCEPT            = 0x46,
    EMM_AUTH_REQUEST             = 0x52,
    EMM_AUTH_RESPONSE            = 0x53,
    EMM_AUTH_REJECT              = 0x54,
    EMM_AUTH_FAILURE             = 0x5C,
    EMM_IDENTITY_REQUEST         = 0x55,
    EMM_IDENTITY_RESPONSE        = 0x56,
    EMM_SECURITY_MODE_COMMAND    = 0x5D,
    EMM_SECURITY_MODE_COMPLETE   = 0x5E,
    EMM_SECURITY_MODE_REJECT     = 0x5F,
    EMM_TAU_REQUEST              = 0x48,
    EMM_TAU_ACCEPT               = 0x49,
    EMM_TAU_COMPLETE             = 0x4A,
    EMM_TAU_REJECT               = 0x4B,
    EMM_SERVICE_REQUEST          = 0x4C,
} emm_msg_type_t;

/** EPS Session Management (ESM) message types - TS 24.301 Table 9.8.2 */
typedef enum {
    ESM_PDN_CONNECTIVITY_REQUEST      = 0xD0,
    ESM_PDN_CONNECTIVITY_REJECT       = 0xD1,
    ESM_PDN_DISCONNECT_REQUEST        = 0xD2,
    ESM_PDN_DISCONNECT_REJECT         = 0xD3,
    ESM_BEARER_RESOURCE_ALLOC_REQ     = 0xD4,
    ESM_ACTIVATE_DEFAULT_BEARER_REQ   = 0xC1,
    ESM_ACTIVATE_DEFAULT_BEARER_ACC   = 0xC2,
    ESM_ACTIVATE_DEFAULT_BEARER_REJ   = 0xC3,
    ESM_ACTIVATE_DEDICATED_BEARER_REQ = 0xC5,
    ESM_ACTIVATE_DEDICATED_BEARER_ACC = 0xC6,
    ESM_DEACTIVATE_BEARER_REQ         = 0xCD,
    ESM_DEACTIVATE_BEARER_ACC         = 0xCE,
} esm_msg_type_t;

/** RRC message types - TS 36.331 */
typedef enum {
    RRC_CONNECTION_REQUEST       = 0x01,
    RRC_CONNECTION_SETUP         = 0x02,
    RRC_CONNECTION_SETUP_COMPLETE = 0x03,
    RRC_CONNECTION_REJECT        = 0x04,
    RRC_CONNECTION_RELEASE       = 0x05,
    RRC_CONNECTION_RECONFIG      = 0x06,
    RRC_CONNECTION_RECONFIG_COMPLETE = 0x07,
    RRC_UL_INFO_TRANSFER         = 0x08,
    RRC_DL_INFO_TRANSFER         = 0x09,
    RRC_SECURITY_MODE_COMMAND    = 0x0A,
    RRC_SECURITY_MODE_COMPLETE   = 0x0B,
} rrc_msg_type_t;

/** EPS Attach type - TS 24.301 Section 9.9.3.11 */
typedef enum {
    EPS_ATTACH_TYPE_EPS_ONLY     = 0x01,
    EPS_ATTACH_TYPE_COMBINED     = 0x02,  /* EPS + IMSI combined */
    EPS_ATTACH_TYPE_EMERGENCY    = 0x06,
} eps_attach_type_t;

/** PDN type - TS 24.301 Section 9.9.4.10 */
typedef enum {
    PDN_TYPE_IPV4                = 0x01,
    PDN_TYPE_IPV6                = 0x02,
    PDN_TYPE_IPV4V6              = 0x03,
    PDN_TYPE_NON_IP              = 0x05,
} pdn_type_t;

/** EMM cause values - TS 24.301 Section 9.9.3.9 */
typedef enum {
    EMM_CAUSE_IMSI_UNKNOWN       = 0x02,
    EMM_CAUSE_ILLEGAL_UE         = 0x03,
    EMM_CAUSE_ILLEGAL_ME         = 0x06,
    EMM_CAUSE_NOT_ALLOWED        = 0x07,
    EMM_CAUSE_PLMN_NOT_ALLOWED   = 0x0B,
    EMM_CAUSE_NO_SUITABLE_CELLS  = 0x0F,
    EMM_CAUSE_NETWORK_FAILURE    = 0x11,
    EMM_CAUSE_CONGESTION         = 0x16,
} emm_cause_t;

/** NAS security algorithm - TS 24.301 Section 9.9.3.23 */
typedef enum {
    NAS_CIPHER_EEA0              = 0x00,  /* Null ciphering */
    NAS_CIPHER_EEA1              = 0x01,  /* SNOW 3G */
    NAS_CIPHER_EEA2              = 0x02,  /* AES */
    NAS_CIPHER_EEA3              = 0x03,  /* ZUC */
} nas_cipher_algo_t;

typedef enum {
    NAS_INTEGRITY_EIA0           = 0x00,  /* Null integrity */
    NAS_INTEGRITY_EIA1           = 0x01,  /* SNOW 3G */
    NAS_INTEGRITY_EIA2           = 0x02,  /* AES */
    NAS_INTEGRITY_EIA3           = 0x03,  /* ZUC */
} nas_integrity_algo_t;

/** UE state machine - TS 24.301 Section 5.1.3.4 */
typedef enum {
    EMM_STATE_DEREGISTERED       = 0,
    EMM_STATE_REG_INITIATED      = 1,
    EMM_STATE_REGISTERED         = 2,
    EMM_STATE_DEREG_INITIATED    = 3,
    EMM_STATE_TAU_INITIATED      = 4,
    EMM_STATE_SERVICE_REQ_INIT   = 5,
} emm_state_t;

/** RRC states */
typedef enum {
    RRC_IDLE                     = 0,
    RRC_CONNECTED                = 1,
} rrc_state_t;

/*============================================================================
 *  STRUCTURE DEFINITIONS
 *==========================================================================*/

/** PLMN identity (MCC + MNC) */
typedef struct {
    uint8_t  mcc[3];        /* Mobile Country Code */
    uint8_t  mnc[3];        /* Mobile Network Code */
    uint8_t  mnc_digit_len; /* 2 or 3 */
} plmn_id_t;

/** Tracking Area Identity */
typedef struct {
    plmn_id_t  plmn;
    uint16_t   tac;         /* Tracking Area Code */
} tai_t;

/** GUTI - Globally Unique Temporary Identifier (TS 24.301 9.9.3.12) */
typedef struct {
    plmn_id_t  plmn;
    uint16_t   mme_group_id;
    uint8_t    mme_code;
    uint32_t   m_tmsi;
} guti_t;

/** EPS bearer QoS - TS 24.301 Section 9.9.4.3 */
typedef struct {
    uint8_t  qci;                /* QoS Class Identifier (1-9) */
    uint32_t max_bitrate_ul;     /* kbps */
    uint32_t max_bitrate_dl;     /* kbps */
    uint32_t guaranteed_br_ul;   /* kbps */
    uint32_t guaranteed_br_dl;   /* kbps */
} eps_qos_t;

/** PDN Address */
typedef struct {
    pdn_type_t type;
    uint8_t    addr[MAX_PDN_ADDR_LEN];
    uint8_t    addr_len;
} pdn_address_t;

/** APN - Access Point Name */
typedef struct {
    char     apn_str[MAX_APN_LEN];
    uint8_t  length;
} apn_t;

/** NAS Security Context */
typedef struct {
    uint8_t            kasme[KASME_LEN];
    uint8_t            nas_enc_key[NAS_KEY_LEN];   /* KNASenc */
    uint8_t            nas_int_key[NAS_KEY_LEN];   /* KNASint */
    nas_cipher_algo_t  cipher_algo;
    nas_integrity_algo_t integrity_algo;
    uint8_t            nas_dl_count;
    uint8_t            nas_ul_count;
    bool               is_valid;
} nas_security_ctx_t;

/** UE Network Capability - TS 24.301 Section 9.9.3.34 */
typedef struct {
    bool eea0;  bool eea1;  bool eea2;  bool eea3;
    bool eia0;  bool eia1;  bool eia2;  bool eia3;
} ue_network_capability_t;

/** EPS Bearer Context */
typedef struct {
    uint8_t         bearer_id;
    bool            is_default;
    bool            is_active;
    eps_qos_t       qos;
    apn_t           apn;
    pdn_address_t   pdn_addr;
} eps_bearer_ctx_t;

/*============================================================================
 *  UE CONTEXT (Master context block - held per UE)
 *==========================================================================*/
typedef struct {
    /* Identity */
    char                    imsi[MAX_IMSI_LEN];
    guti_t                  guti;
    bool                    guti_valid;

    /* EMM state */
    emm_state_t             emm_state;
    eps_attach_type_t       attach_type;

    /* RRC state */
    rrc_state_t             rrc_state;
    uint16_t                c_rnti;         /* Cell-RNTI assigned by eNB */

    /* Security */
    nas_security_ctx_t      security_ctx;
    ue_network_capability_t ue_capability;

    /* Authentication vectors */
    uint8_t                 auth_rand[AUTH_RAND_LEN];
    uint8_t                 auth_autn[AUTH_AUTN_LEN];
    uint8_t                 auth_res[AUTH_RES_LEN];

    /* Session */
    eps_bearer_ctx_t        bearer[MAX_BEARER_ID + 1];
    uint8_t                 default_bearer_id;
    apn_t                   requested_apn;
    pdn_type_t              requested_pdn_type;

    /* TAI */
    tai_t                   tai_list[MAX_TAI_LIST];
    uint8_t                 tai_list_count;

} ue_context_t;

/*============================================================================
 *  FUNCTION PROTOTYPES (cross-module interfaces)
 *==========================================================================*/

/* Utility */
void     lte_print_hex(const char *label, const uint8_t *data, uint8_t len);
void     lte_generate_random(uint8_t *buf, uint8_t len);
void     lte_delay_ms(uint32_t ms);
const char* emm_state_to_str(emm_state_t state);
const char* rrc_state_to_str(rrc_state_t state);
const char* emm_msg_type_to_str(emm_msg_type_t type);

#endif /* LTE_COMMON_H */
