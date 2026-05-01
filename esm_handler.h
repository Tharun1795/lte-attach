/**
 * @file    esm_handler.h
 * @brief   ESM (EPS Session Management) layer interface
 * @details Implements ESM procedures per 3GPP TS 24.301 Section 6.4
 *          Handles: PDN Connectivity, Default/Dedicated Bearer activation
 */

#ifndef ESM_HANDLER_H
#define ESM_HANDLER_H

#include "lte_common.h"

/*============================================================================
 *  ESM PDU STRUCTURES (TS 24.301 Section 8.3)
 *==========================================================================*/

/** PDN Connectivity Request (TS 24.301 Section 8.3.20) */
typedef struct {
    uint8_t         eps_bearer_id;     /* 0 for initial request */
    uint8_t         pti;               /* Procedure Transaction Identity */
    esm_msg_type_t  msg_type;
    pdn_type_t      pdn_type;
    uint8_t         request_type;      /* Initial/Handover/Emergency */
    apn_t           apn;
    bool            apn_present;
} esm_pdn_conn_request_t;

/** Activate Default EPS Bearer Context Request (TS 24.301 Section 8.3.6) */
typedef struct {
    uint8_t         eps_bearer_id;
    uint8_t         pti;
    esm_msg_type_t  msg_type;
    eps_qos_t       qos;
    apn_t           apn;
    pdn_address_t   pdn_addr;
    /* Optional IEs */
    bool            apn_ambr_present;
    uint32_t        apn_ambr_dl;       /* kbps */
    uint32_t        apn_ambr_ul;       /* kbps */
} esm_act_def_bearer_req_t;

/** Activate Default EPS Bearer Context Accept (TS 24.301 Section 8.3.5) */
typedef struct {
    uint8_t         eps_bearer_id;
    uint8_t         pti;
    esm_msg_type_t  msg_type;
} esm_act_def_bearer_acc_t;

/*============================================================================
 *  ESM LAYER API
 *==========================================================================*/

/**
 * @brief  Build PDN Connectivity Request (part of Attach Request ESM container)
 * @param  ctx   UE context
 * @param  msg   Output ESM message
 * @return LTE_SUCCESS or error code
 */
int esm_build_pdn_connectivity_request(ue_context_t *ctx,
                                        esm_pdn_conn_request_t *msg);

/**
 * @brief  Process Activate Default Bearer Request from MME
 * @param  ctx  UE context
 * @param  req  Received bearer activation request
 * @return LTE_SUCCESS or error code
 */
int esm_process_act_default_bearer_req(ue_context_t *ctx,
                                        esm_act_def_bearer_req_t *req);

/**
 * @brief  Build Activate Default Bearer Accept (UE → MME)
 * @param  ctx  UE context
 * @param  msg  Output bearer accept message
 * @return LTE_SUCCESS or error code
 */
int esm_build_act_default_bearer_accept(ue_context_t *ctx,
                                         esm_act_def_bearer_acc_t *msg);

/**
 * @brief  Allocate a new EPS bearer context
 * @param  ctx       UE context
 * @param  bearer_id EPS bearer identity (5-15)
 * @return Pointer to bearer context or NULL
 */
eps_bearer_ctx_t* esm_allocate_bearer(ue_context_t *ctx, uint8_t bearer_id);

#endif /* ESM_HANDLER_H */
