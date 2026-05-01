/**
 * @file    esm_handler.c
 * @brief   ESM (EPS Session Management) layer implementation
 * @details Implements ESM procedures per 3GPP TS 24.301 Section 6
 *
 * LAYER CONTEXT:
 *   ESM is the lower NAS sublayer responsible for:
 *   - PDN connectivity management
 *   - EPS Bearer context management (default + dedicated)
 *   - QoS and TFT handling
 *
 *   ESM messages are carried INSIDE EMM messages as "ESM containers"
 *   (piggybacked in Attach Request / Attach Accept / Attach Complete)
 *
 * BEARER MODEL:
 *   - Default bearer: Always-on bearer created during Attach
 *     (identified by EPS Bearer ID 5, QCI 9 typically)
 *   - Dedicated bearer: Created on-demand for specific QoS flows
 *     (identified by EPS Bearer ID 6-15)
 */

#include "esm_handler.h"

/*============================================================================
 *  BEARER MANAGEMENT
 *==========================================================================*/

eps_bearer_ctx_t* esm_allocate_bearer(ue_context_t *ctx, uint8_t bearer_id)
{
    if (ctx == NULL || bearer_id > MAX_BEARER_ID || bearer_id < 5) {
        LOG_ERROR("Invalid bearer ID %d (valid range: 5-11)", bearer_id);
        return NULL;
    }

    eps_bearer_ctx_t *bearer = &ctx->bearer[bearer_id];
    memset(bearer, 0, sizeof(*bearer));
    bearer->bearer_id = bearer_id;

    LOG_ESM("Bearer context allocated: EBI=%d", bearer_id);
    return bearer;
}

/*============================================================================
 *  PDN CONNECTIVITY REQUEST (TS 24.301 Section 8.3.20)
 *  Piggybacked in Attach Request ESM container
 *==========================================================================*/

int esm_build_pdn_connectivity_request(ue_context_t *ctx,
                                        esm_pdn_conn_request_t *msg)
{
    if (ctx == NULL || msg == NULL) {
        return LTE_INVALID_PARAM;
    }

    memset(msg, 0, sizeof(*msg));
    msg->eps_bearer_id = 0x00;          /* Unassigned for initial request */
    msg->pti = 0x01;                    /* Procedure Transaction ID */
    msg->msg_type = ESM_PDN_CONNECTIVITY_REQUEST;
    msg->pdn_type = ctx->requested_pdn_type;
    msg->request_type = 0x01;           /* Initial request */

    /* APN */
    if (ctx->requested_apn.length > 0) {
        memcpy(&msg->apn, &ctx->requested_apn, sizeof(apn_t));
        msg->apn_present = true;
    }

    LOG_ESM("  ┌─── ESM Container (inside Attach Request) ────┐");
    LOG_ESM("  │ ESM: PDN CONNECTIVITY REQUEST (0x%02X)        │", msg->msg_type);
    LOG_ESM("  │ EPS Bearer ID   : 0 (unassigned)             │");
    LOG_ESM("  │ PTI             : %d                          │", msg->pti);
    LOG_ESM("  │ PDN Type        : %s                      │",
            msg->pdn_type == PDN_TYPE_IPV4 ? "IPv4    " :
            msg->pdn_type == PDN_TYPE_IPV6 ? "IPv6    " : "IPv4v6  ");
    LOG_ESM("  │ Request Type    : Initial Request             │");

    if (msg->apn_present) {
        LOG_ESM("  │ APN             : %s               │", msg->apn.apn_str);
    } else {
        LOG_ESM("  │ APN             : (use default from HSS)     │");
    }

    LOG_ESM("  └───────────────────────────────────────────────┘");

    return LTE_SUCCESS;
}

/*============================================================================
 *  ACTIVATE DEFAULT BEARER (TS 24.301 Section 8.3.6)
 *  Received inside Attach Accept ESM container
 *==========================================================================*/

int esm_process_act_default_bearer_req(ue_context_t *ctx,
                                        esm_act_def_bearer_req_t *req)
{
    if (ctx == NULL || req == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_SEPARATOR();
    LOG_ESM("╔══ STEP 9: DEFAULT BEARER ACTIVATION ══╗");

    LOG_ESM("  ┌─── ESM Container (inside Attach Accept) ─────┐");
    LOG_ESM("  │ ESM: ACTIVATE DEFAULT EPS BEARER CTX REQ     │");
    LOG_ESM("  │      (0x%02X)                                  │", req->msg_type);
    LOG_ESM("  │ EPS Bearer ID   : %d (default bearer)         │", req->eps_bearer_id);
    LOG_ESM("  │ QoS:                                          │");
    LOG_ESM("  │   QCI           : %d                           │", req->qos.qci);
    LOG_ESM("  │   Max BR UL     : %d kbps                     │", req->qos.max_bitrate_ul);
    LOG_ESM("  │   Max BR DL     : %d kbps                     │", req->qos.max_bitrate_dl);
    LOG_ESM("  │ APN             : %s                │", req->apn.apn_str);
    LOG_ESM("  │ PDN Address:                                  │");

    if (req->pdn_addr.type == PDN_TYPE_IPV4) {
        LOG_ESM("  │   Type          : IPv4                        │");
        LOG_ESM("  │   Address       : %d.%d.%d.%d             │",
                req->pdn_addr.addr[0], req->pdn_addr.addr[1],
                req->pdn_addr.addr[2], req->pdn_addr.addr[3]);
    }

    if (req->apn_ambr_present) {
        LOG_ESM("  │ APN-AMBR DL     : %d kbps                    │", req->apn_ambr_dl);
        LOG_ESM("  │ APN-AMBR UL     : %d kbps                    │", req->apn_ambr_ul);
    }
    LOG_ESM("  └───────────────────────────────────────────────┘");

    /* Allocate and configure bearer context */
    eps_bearer_ctx_t *bearer = esm_allocate_bearer(ctx, req->eps_bearer_id);
    if (bearer == NULL) {
        LOG_ERROR("Failed to allocate bearer EBI=%d", req->eps_bearer_id);
        return LTE_FAILURE;
    }

    bearer->is_default = true;
    bearer->is_active = true;
    bearer->qos = req->qos;
    memcpy(&bearer->apn, &req->apn, sizeof(apn_t));
    memcpy(&bearer->pdn_addr, &req->pdn_addr, sizeof(pdn_address_t));

    ctx->default_bearer_id = req->eps_bearer_id;

    LOG_ESM("  ✓ Default bearer context stored (EBI=%d)", req->eps_bearer_id);
    LOG_ESM("  ✓ IP address assigned: %d.%d.%d.%d",
            req->pdn_addr.addr[0], req->pdn_addr.addr[1],
            req->pdn_addr.addr[2], req->pdn_addr.addr[3]);

    return LTE_SUCCESS;
}

/*============================================================================
 *  ACTIVATE DEFAULT BEARER ACCEPT (TS 24.301 Section 8.3.5)
 *  Piggybacked in Attach Complete
 *==========================================================================*/

int esm_build_act_default_bearer_accept(ue_context_t *ctx,
                                         esm_act_def_bearer_acc_t *msg)
{
    if (ctx == NULL || msg == NULL) {
        return LTE_INVALID_PARAM;
    }

    memset(msg, 0, sizeof(*msg));
    msg->eps_bearer_id = ctx->default_bearer_id;
    msg->pti = 0x00;  /* No PTI for accept */
    msg->msg_type = ESM_ACTIVATE_DEFAULT_BEARER_ACC;

    LOG_ESM("  ┌─── ESM Container (inside Attach Complete) ───┐");
    LOG_ESM("  │ ESM: ACTIVATE DEFAULT EPS BEARER CTX ACCEPT  │");
    LOG_ESM("  │      (0x%02X)                                  │", msg->msg_type);
    LOG_ESM("  │ EPS Bearer ID   : %d                          │", msg->eps_bearer_id);
    LOG_ESM("  └───────────────────────────────────────────────┘");

    return LTE_SUCCESS;
}
