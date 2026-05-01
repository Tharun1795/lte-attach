/**
 * @file    rrc_handler.c
 * @brief   RRC (Radio Resource Control) layer implementation
 * @details Implements TS 36.331 RRC connection procedures
 *
 * In a real protocol stack (e.g., Qualcomm/MediaTek), RRC sits in L3 and
 * interfaces with MAC/RLC below (via SAPs) and NAS above. Here we simulate
 * the key message exchanges relevant to the Attach procedure.
 *
 * CALL FLOW CONTEXT:
 *   Step 1: UE → eNB : RRC Connection Request  (on SRB0/CCCH)
 *   Step 2: eNB → UE : RRC Connection Setup     (SRB0/CCCH)
 *   Step 3: UE → eNB : RRC Connection Setup Complete (SRB1/DCCH)
 *                       [piggybacked NAS: Attach Request]
 */

#include "rrc_handler.h"

/*============================================================================
 *  INTERNAL HELPERS
 *==========================================================================*/

/**
 * @brief  Simulate SRB0 (CCCH) transmission
 * @note   In real stack, this goes through MAC → PHY → air interface
 */
static void rrc_send_on_ccch(const char *msg_name)
{
    LOG_RRC("Sending on SRB0 (CCCH): %s", msg_name);
}

/**
 * @brief  Simulate SRB1 (DCCH) transmission
 * @note   SRB1 is established during RRC Connection Setup
 */
static void rrc_send_on_dcch(const char *msg_name)
{
    LOG_RRC("Sending on SRB1 (DCCH): %s", msg_name);
}

/*============================================================================
 *  RRC CONNECTION ESTABLISHMENT (TS 36.331 Section 5.3.3)
 *==========================================================================*/

int rrc_send_connection_request(ue_context_t *ctx)
{
    rrc_conn_request_t req;

    if (ctx == NULL) {
        LOG_ERROR("NULL UE context");
        return LTE_INVALID_PARAM;
    }

    LOG_SEPARATOR();
    LOG_RRC("╔══ STEP 1: RRC CONNECTION REQUEST ══╗");

    /* Build RRC Connection Request */
    memset(&req, 0, sizeof(req));
    req.msg_type = RRC_CONNECTION_REQUEST;
    req.ue_identity = (uint64_t)rand();  /* Random value for initial access */
    req.establishment_cause = 0x03;      /* mo-Signalling (for Attach) */

    LOG_RRC("  Message Type       : RRCConnectionRequest");
    LOG_RRC("  UE Identity        : 0x%08llX (random value)",
            (unsigned long long)req.ue_identity);
    LOG_RRC("  Establishment Cause: mo-Signalling (0x%02X)", req.establishment_cause);
    LOG_RRC("  Channel            : SRB0 / CCCH (contention-based)");

    rrc_send_on_ccch("RRCConnectionRequest");

    LOG_ARROW_RIGHT("UE", "eNB", "RRC Connection Request");
    LOG_RRC("  → UE performs Random Access (RACH: Preamble → RAR → Msg3 → Msg4)");

    /* UE stays in RRC_IDLE until Setup is received */
    LOG_RRC("  UE State: %s → (waiting for Setup)", rrc_state_to_str(ctx->rrc_state));

    return LTE_SUCCESS;
}

int rrc_process_connection_setup(ue_context_t *ctx, rrc_conn_setup_t *setup)
{
    if (ctx == NULL || setup == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_SEPARATOR();
    LOG_RRC("╔══ STEP 2: RRC CONNECTION SETUP ══╗");

    LOG_ARROW_LEFT("UE", "eNB", "RRC Connection Setup");

    /* eNB assigns C-RNTI and configures SRB1 */
    ctx->c_rnti = setup->c_rnti;
    ctx->rrc_state = RRC_CONNECTED;

    LOG_RRC("  Message Type  : RRCConnectionSetup");
    LOG_RRC("  C-RNTI        : 0x%04X (assigned by eNB)", ctx->c_rnti);
    LOG_RRC("  SRB1 Config   : Established (logical ch 1)");
    LOG_RRC("  MAC Config    : DRX cycle, BSR config applied");
    LOG_RRC("  PHY Config    : CQI reporting, SR config, SRS config");
    LOG_RRC("  ────────────────────────────────────────────");
    LOG_RRC("  UE State: RRC_IDLE → %s", rrc_state_to_str(ctx->rrc_state));
    LOG_RRC("  ✓ SRB1 (DCCH) now available for NAS signalling");

    return LTE_SUCCESS;
}

int rrc_send_connection_setup_complete(ue_context_t *ctx,
                                       uint8_t *nas_pdu, uint16_t nas_len)
{
    if (ctx == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_SEPARATOR();
    LOG_RRC("╔══ STEP 3: RRC CONNECTION SETUP COMPLETE ══╗");

    LOG_RRC("  Message Type     : RRCConnectionSetupComplete");
    LOG_RRC("  Selected PLMN    : MCC=%d%d%d MNC=%d%d",
            ctx->tai_list[0].plmn.mcc[0], ctx->tai_list[0].plmn.mcc[1],
            ctx->tai_list[0].plmn.mcc[2],
            ctx->tai_list[0].plmn.mnc[0], ctx->tai_list[0].plmn.mnc[1]);
    LOG_RRC("  NAS PDU          : %d bytes (Attach Request piggybacked)", nas_len);
    LOG_RRC("  Channel          : SRB1 / DCCH");

    rrc_send_on_dcch("RRCConnectionSetupComplete");

    LOG_ARROW_RIGHT("UE", "eNB", "RRC Conn Setup Complete + NAS Attach Req");
    LOG_RRC("  → eNB wraps NAS in S1AP: Initial UE Message → MME");

    return LTE_SUCCESS;
}

/*============================================================================
 *  NAS MESSAGE TRANSPORT (UL/DL Information Transfer)
 *==========================================================================*/

int rrc_send_ul_info_transfer(ue_context_t *ctx,
                               uint8_t *nas_pdu, uint16_t nas_len)
{
    if (ctx == NULL || ctx->rrc_state != RRC_CONNECTED) {
        LOG_ERROR("RRC not connected - cannot send UL info transfer");
        return LTE_FAILURE;
    }

    LOG_RRC("UL Information Transfer: NAS PDU (%d bytes) on SRB1 (DCCH)",
            nas_len);
    LOG_RRC("  → eNB: S1AP Uplink NAS Transport → MME");

    rrc_send_on_dcch("ULInformationTransfer");

    return LTE_SUCCESS;
}

int rrc_process_dl_info_transfer(ue_context_t *ctx,
                                  uint8_t *nas_pdu, uint16_t nas_len)
{
    if (ctx == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_RRC("DL Information Transfer: NAS PDU (%d bytes) received on SRB1",
            nas_len);
    LOG_RRC("  ← S1AP Downlink NAS Transport from MME");

    return LTE_SUCCESS;
}

/*============================================================================
 *  RRC CONNECTION RECONFIGURATION (TS 36.331 Section 5.3.5)
 *  Used for: DRB establishment after Attach Accept
 *==========================================================================*/

int rrc_process_connection_reconfiguration(ue_context_t *ctx,
                                            rrc_conn_reconfig_t *reconfig)
{
    if (ctx == NULL || reconfig == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_SEPARATOR();
    LOG_RRC("╔══ RRC CONNECTION RECONFIGURATION ══╗");
    LOG_ARROW_LEFT("UE", "eNB", "RRC Connection Reconfiguration");

    LOG_RRC("  Message Type       : RRCConnectionReconfiguration");
    LOG_RRC("  Radio Resource Cfg : %s",
            reconfig->radio_resource_config_present ? "Present" : "Not present");

    for (uint8_t i = 0; i < reconfig->drb_to_add_count; i++) {
        LOG_RRC("  DRB to Add         : DRB-ID %d (maps to EPS Bearer %d)",
                reconfig->drb_ids[i], reconfig->drb_ids[i]);
    }

    if (reconfig->nas_pdu != NULL) {
        LOG_RRC("  NAS PDU            : %d bytes (piggybacked)", reconfig->nas_pdu_len);
    }

    LOG_RRC("  ✓ Data Radio Bearers (DRBs) established for user plane");
    LOG_RRC("  ✓ PDCP/RLC/MAC configs applied for DRBs");

    return LTE_SUCCESS;
}

int rrc_send_connection_reconfig_complete(ue_context_t *ctx)
{
    if (ctx == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_RRC("  Sending RRCConnectionReconfigurationComplete on DCCH");
    LOG_ARROW_RIGHT("UE", "eNB", "RRC Connection Reconfiguration Complete");

    rrc_send_on_dcch("RRCConnectionReconfigurationComplete");

    return LTE_SUCCESS;
}
