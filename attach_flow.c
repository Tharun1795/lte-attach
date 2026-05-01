/**
 * @file    attach_flow.c
 * @brief   LTE Attach Call Flow Orchestrator
 * @details Drives the complete end-to-end LTE Initial Attach procedure
 *
 * ═══════════════════════════════════════════════════════════════════════
 *  COMPLETE LTE INITIAL ATTACH CALL FLOW (3GPP TS 24.301 / TS 36.331)
 * ═══════════════════════════════════════════════════════════════════════
 *
 *   UE                    eNB                   MME          SGW/PGW    HSS
 *   │                      │                     │             │         │
 *   │  1. RRC Conn Req     │                     │             │         │
 *   │─────────────────────>│                     │             │         │
 *   │  2. RRC Conn Setup   │                     │             │         │
 *   │<─────────────────────│                     │             │         │
 *   │  3. RRC Conn Setup   │  S1AP: Initial UE   │             │         │
 *   │     Complete +       │  Message            │             │         │
 *   │  4. NAS Attach Req   │────────────────────>│             │         │
 *   │     (+ ESM: PDN      │                     │  S6a: AIR   │         │
 *   │      Conn Req)       │                     │─────────────────────>│
 *   │                      │                     │  S6a: AIA   │         │
 *   │                      │                     │<─────────────────────│
 *   │  5. NAS Auth Req     │  S1AP: DL NAS       │             │         │
 *   │<─────────────────────│<────────────────────│             │         │
 *   │  5. NAS Auth Rsp     │  S1AP: UL NAS       │             │         │
 *   │─────────────────────>│────────────────────>│             │         │
 *   │                      │                     │ Verify RES  │         │
 *   │  6. NAS SMC          │  S1AP: DL NAS       │             │         │
 *   │<─────────────────────│<────────────────────│             │         │
 *   │  6. NAS SMC Complete │  S1AP: UL NAS       │             │         │
 *   │─────────────────────>│────────────────────>│             │         │
 *   │                      │                     │ S11: Create │         │
 *   │                      │                     │ Session Req │         │
 *   │                      │                     │────────────>│ S5: CSR │
 *   │                      │                     │             │────────>│
 *   │                      │                     │             │ IP alloc│
 *   │                      │                     │             │<────────│
 *   │                      │                     │ S11: Create │         │
 *   │                      │                     │ Session Rsp │         │
 *   │                      │                     │<────────────│         │
 *   │  8. NAS Attach       │  S1AP: Init Ctx     │             │         │
 *   │     Accept +         │  Setup Req          │             │         │
 *   │  9. ESM: Act Def     │  (+ E-RAB Setup)    │             │         │
 *   │     Bearer Req       │<────────────────────│             │         │
 *   │<─────────────────────│                     │             │         │
 *   │  RRC Reconfig        │                     │             │         │
 *   │  (DRB Setup)         │  S1AP: Init Ctx     │             │         │
 *   │  RRC Reconfig Cmp    │  Setup Rsp          │             │         │
 *   │─────────────────────>│────────────────────>│             │         │
 *   │ 10. NAS Attach       │  S1AP: UL NAS       │             │         │
 *   │     Complete +       │                     │             │         │
 *   │     ESM: Act Def     │                     │             │         │
 *   │     Bearer Accept    │────────────────────>│             │         │
 *   │                      │                     │ S11: Modify │         │
 *   │                      │                     │ Bearer Req  │         │
 *   │                      │                     │────────────>│         │
 *   │                      │                     │<────────────│         │
 *   │                      │                     │  S6a: ULR   │         │
 *   │                      │                     │─────────────────────>│
 *   │                      │                     │  S6a: ULA   │         │
 *   │                      │                     │<─────────────────────│
 *   │                      │                     │             │         │
 *   │  ★ UE REGISTERED - Data can now flow ★    │             │         │
 *   │═══════════════════════════════════════════════════════════════════│
 */

#include "lte_common.h"
#include "rrc_handler.h"
#include "emm_handler.h"
#include "esm_handler.h"
#include "mme_handler.h"

/*============================================================================
 *  ATTACH FLOW HEADER
 *==========================================================================*/

/** Header declaration for the attach orchestrator */
int lte_execute_attach_flow(void);

/*============================================================================
 *  UE CONTEXT INITIALISATION
 *==========================================================================*/

static void ue_context_init(ue_context_t *ctx)
{
    memset(ctx, 0, sizeof(*ctx));

    /* UE identity */
    snprintf(ctx->imsi, MAX_IMSI_LEN, "234201234567890");
    ctx->guti_valid = false;

    /* Initial states */
    ctx->emm_state = EMM_STATE_DEREGISTERED;
    ctx->rrc_state = RRC_IDLE;
    ctx->attach_type = EPS_ATTACH_TYPE_COMBINED;

    /* UE capability */
    ctx->ue_capability.eea0 = true;  /* NULL ciphering */
    ctx->ue_capability.eea1 = true;  /* SNOW 3G */
    ctx->ue_capability.eea2 = true;  /* AES */
    ctx->ue_capability.eea3 = false; /* ZUC - not supported */
    ctx->ue_capability.eia1 = true;  /* SNOW 3G integrity */
    ctx->ue_capability.eia2 = true;  /* AES integrity */
    ctx->ue_capability.eia3 = false;

    /* Requested PDN */
    ctx->requested_pdn_type = PDN_TYPE_IPV4;
    snprintf(ctx->requested_apn.apn_str, MAX_APN_LEN, "three.co.uk");
    ctx->requested_apn.length = strlen("three.co.uk");

    /* Initial TAI (from cell selection/reselection) */
    ctx->tai_list[0].plmn.mcc[0] = 2;
    ctx->tai_list[0].plmn.mcc[1] = 3;
    ctx->tai_list[0].plmn.mcc[2] = 4;
    ctx->tai_list[0].plmn.mnc[0] = 2;
    ctx->tai_list[0].plmn.mnc[1] = 0;
    ctx->tai_list[0].plmn.mnc_digit_len = 2;
    ctx->tai_list[0].tac = 0x0001;
    ctx->tai_list_count = 1;

    LOG_INFO("UE Context initialised:");
    LOG_INFO("  IMSI      : %s", ctx->imsi);
    LOG_INFO("  EMM State : %s", emm_state_to_str(ctx->emm_state));
    LOG_INFO("  RRC State : %s", rrc_state_to_str(ctx->rrc_state));
    LOG_INFO("  APN       : %s", ctx->requested_apn.apn_str);
    LOG_INFO("  PDN Type  : IPv4");
}

/*============================================================================
 *  MAIN ATTACH FLOW EXECUTION
 *==========================================================================*/

int lte_execute_attach_flow(void)
{
    int ret;
    ue_context_t ue_ctx;
    mme_context_t mme_ctx;

    /* Initialise contexts */
    ue_context_init(&ue_ctx);
    mme_init(&mme_ctx);
    mme_ctx.ue_ctx = &ue_ctx;

    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════════╗\n");
    printf("║       4G LTE INITIAL ATTACH PROCEDURE - CALL FLOW           ║\n");
    printf("║       3GPP TS 24.301 / TS 36.331 / TS 33.401               ║\n");
    printf("╚═══════════════════════════════════════════════════════════════╝\n");
    printf("\n");

    /* ═══════════════════════════════════════════════════════════════════
     *  PHASE 1: RRC CONNECTION ESTABLISHMENT (TS 36.331)
     * ═══════════════════════════════════════════════════════════════════ */

    printf("\n\033[1;36m▓▓▓ PHASE 1: RRC CONNECTION ESTABLISHMENT ▓▓▓\033[0m\n\n");

    /* Step 1: RRC Connection Request (UE → eNB) */
    ret = rrc_send_connection_request(&ue_ctx);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("RRC Connection Request failed");
        return ret;
    }

    /* Step 2: RRC Connection Setup (eNB → UE) */
    rrc_conn_setup_t rrc_setup = {
        .msg_type = RRC_CONNECTION_SETUP,
        .c_rnti = 0x1234,
        .srb1_config = 1,
        .mac_config = 1,
        .phy_config = 1,
    };
    ret = rrc_process_connection_setup(&ue_ctx, &rrc_setup);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("RRC Connection Setup processing failed");
        return ret;
    }

    /* ═══════════════════════════════════════════════════════════════════
     *  PHASE 2: NAS ATTACH + ESM (TS 24.301)
     * ═══════════════════════════════════════════════════════════════════ */

    printf("\n\033[1;35m▓▓▓ PHASE 2: NAS ATTACH SIGNALLING ▓▓▓\033[0m\n\n");

    /* Step 3+4: Build NAS Attach Request with piggybacked ESM */
    emm_attach_request_t attach_req;
    ret = emm_build_attach_request(&ue_ctx, &attach_req);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Attach Request build failed");
        return ret;
    }

    /* ESM container: PDN Connectivity Request */
    esm_pdn_conn_request_t pdn_req;
    ret = esm_build_pdn_connectivity_request(&ue_ctx, &pdn_req);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("PDN Connectivity Request build failed");
        return ret;
    }

    /* Step 3: RRC Connection Setup Complete (piggybacks Attach Request) */
    ret = rrc_send_connection_setup_complete(&ue_ctx,
            (uint8_t*)&attach_req, sizeof(attach_req));
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("RRC Conn Setup Complete failed");
        return ret;
    }

    /* MME processes Attach Request */
    ret = mme_process_attach_request(&mme_ctx, &attach_req);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("MME Attach Request processing failed");
        return ret;
    }

    /* ═══════════════════════════════════════════════════════════════════
     *  PHASE 3: AUTHENTICATION (TS 33.401 EPS-AKA)
     * ═══════════════════════════════════════════════════════════════════ */

    printf("\n\033[1;33m▓▓▓ PHASE 3: EPS AUTHENTICATION (AKA) ▓▓▓\033[0m\n\n");

    /* Step 5a: MME generates Auth Request */
    emm_auth_request_t auth_req;
    ret = mme_generate_auth_request(&mme_ctx, &auth_req);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Auth Request generation failed");
        return ret;
    }

    /* Step 5b: UE processes Auth Request, generates Auth Response */
    emm_auth_response_t auth_rsp;
    ret = emm_process_auth_request(&ue_ctx, &auth_req, &auth_rsp);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Auth Request processing failed");
        return ret;
    }

    /* RRC transport: Auth Response → MME */
    rrc_send_ul_info_transfer(&ue_ctx, (uint8_t*)&auth_rsp, sizeof(auth_rsp));

    /* Step 5c: MME validates Auth Response */
    ret = mme_validate_auth_response(&mme_ctx, &auth_rsp);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Authentication FAILED - Attach rejected");
        return ret;
    }

    /* ═══════════════════════════════════════════════════════════════════
     *  PHASE 4: NAS SECURITY (TS 24.301 Section 5.4.3)
     * ═══════════════════════════════════════════════════════════════════ */

    printf("\n\033[1;34m▓▓▓ PHASE 4: NAS SECURITY ACTIVATION ▓▓▓\033[0m\n\n");

    /* Step 6a: MME generates Security Mode Command */
    emm_security_mode_cmd_t smc;
    ret = mme_generate_security_mode_cmd(&mme_ctx, &smc);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Security Mode Command generation failed");
        return ret;
    }

    /* Step 6b: UE processes SMC, generates SMC Complete */
    emm_security_mode_complete_t smc_complete;
    ret = emm_process_security_mode_cmd(&ue_ctx, &smc, &smc_complete);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Security Mode processing failed");
        return ret;
    }

    /* RRC transport: SMC Complete → MME */
    rrc_send_ul_info_transfer(&ue_ctx,
            (uint8_t*)&smc_complete, sizeof(smc_complete));

    /* Step 6c: MME processes SMC Complete */
    ret = mme_process_security_mode_complete(&mme_ctx, &smc_complete);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Security Mode Complete processing failed");
        return ret;
    }

    /* ═══════════════════════════════════════════════════════════════════
     *  PHASE 5: SESSION CREATION (S11/S5 GTPv2-C)
     * ═══════════════════════════════════════════════════════════════════ */

    printf("\n\033[1;32m▓▓▓ PHASE 5: SESSION CREATION (GTP) ▓▓▓\033[0m\n\n");

    /* Step 7: MME creates session via SGW/PGW */
    ret = mme_create_session(&mme_ctx);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Session creation failed");
        return ret;
    }

    /* ═══════════════════════════════════════════════════════════════════
     *  PHASE 6: ATTACH ACCEPT + DEFAULT BEARER ACTIVATION
     * ═══════════════════════════════════════════════════════════════════ */

    printf("\n\033[1;36m▓▓▓ PHASE 6: ATTACH ACCEPT + BEARER SETUP ▓▓▓\033[0m\n\n");

    /* Step 8: MME builds and sends Attach Accept */
    emm_attach_accept_t attach_accept;
    ret = mme_build_attach_accept(&mme_ctx, &attach_accept);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Attach Accept build failed");
        return ret;
    }

    /* RRC: DL Info Transfer (Attach Accept) */
    rrc_process_dl_info_transfer(&ue_ctx,
            (uint8_t*)&attach_accept, sizeof(attach_accept));

    /* UE processes Attach Accept */
    ret = emm_process_attach_accept(&ue_ctx, &attach_accept);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Attach Accept processing failed");
        return ret;
    }

    /* Step 9: ESM - Activate Default Bearer (inside Attach Accept) */
    esm_act_def_bearer_req_t def_bearer_req = {
        .eps_bearer_id = 5,
        .pti = 0x01,
        .msg_type = ESM_ACTIVATE_DEFAULT_BEARER_REQ,
        .qos = { .qci = 9, .max_bitrate_ul = 50000, .max_bitrate_dl = 100000 },
        .apn = { .apn_str = "three.co.uk", .length = 11 },
        .pdn_addr = {
            .type = PDN_TYPE_IPV4,
            .addr = { 10, 45, 0, 2 },
            .addr_len = 4,
        },
        .apn_ambr_present = true,
        .apn_ambr_dl = 150000,
        .apn_ambr_ul = 50000,
    };

    ret = esm_process_act_default_bearer_req(&ue_ctx, &def_bearer_req);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Default bearer activation failed");
        return ret;
    }

    /* RRC Connection Reconfiguration (DRB setup for user plane) */
    rrc_conn_reconfig_t reconfig = {
        .msg_type = RRC_CONNECTION_RECONFIG,
        .radio_resource_config_present = true,
        .drb_to_add_count = 1,
        .drb_ids = { 5 },
        .nas_pdu = NULL,
        .nas_pdu_len = 0,
    };
    rrc_process_connection_reconfiguration(&ue_ctx, &reconfig);
    rrc_send_connection_reconfig_complete(&ue_ctx);

    /* ═══════════════════════════════════════════════════════════════════
     *  PHASE 7: ATTACH COMPLETE (Final)
     * ═══════════════════════════════════════════════════════════════════ */

    printf("\n\033[1;35m▓▓▓ PHASE 7: ATTACH COMPLETE ▓▓▓\033[0m\n\n");

    /* ESM: Build Activate Default Bearer Accept */
    esm_act_def_bearer_acc_t bearer_accept;
    ret = esm_build_act_default_bearer_accept(&ue_ctx, &bearer_accept);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Bearer accept build failed");
        return ret;
    }

    /* Step 10: NAS Attach Complete */
    emm_attach_complete_t attach_complete;
    ret = emm_build_attach_complete(&ue_ctx, &attach_complete);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("Attach Complete build failed");
        return ret;
    }

    /* RRC transport */
    rrc_send_ul_info_transfer(&ue_ctx,
            (uint8_t*)&attach_complete, sizeof(attach_complete));

    /* MME processes Attach Complete */
    ret = mme_process_attach_complete(&mme_ctx, &attach_complete);
    if (ret != LTE_SUCCESS) {
        LOG_ERROR("MME Attach Complete processing failed");
        return ret;
    }

    /* ═══════════════════════════════════════════════════════════════════
     *  ATTACH COMPLETE - SUMMARY
     * ═══════════════════════════════════════════════════════════════════ */

    printf("\n");
    printf("╔═══════════════════════════════════════════════════════════════╗\n");
    printf("║              ★ LTE ATTACH COMPLETE - SUMMARY ★              ║\n");
    printf("╠═══════════════════════════════════════════════════════════════╣\n");
    printf("║                                                             ║\n");
    printf("║  UE Identity                                                ║\n");
    printf("║    IMSI        : %s                             ║\n", ue_ctx.imsi);
    printf("║    GUTI M-TMSI : 0x%08X                                ║\n", ue_ctx.guti.m_tmsi);
    printf("║                                                             ║\n");
    printf("║  States                                                     ║\n");
    printf("║    EMM State   : %s                          ║\n",
            emm_state_to_str(ue_ctx.emm_state));
    printf("║    RRC State   : %s                              ║\n",
            rrc_state_to_str(ue_ctx.rrc_state));
    printf("║                                                             ║\n");
    printf("║  Security                                                   ║\n");
    printf("║    Ciphering   : EEA2 (AES)                                 ║\n");
    printf("║    Integrity   : EIA2 (AES)                                 ║\n");
    printf("║    NAS Security: ACTIVE                                     ║\n");
    printf("║                                                             ║\n");
    printf("║  Bearer                                                     ║\n");
    printf("║    Default EBI : %d                                          ║\n",
            ue_ctx.default_bearer_id);
    printf("║    QCI         : %d (Best Effort)                            ║\n",
            ue_ctx.bearer[ue_ctx.default_bearer_id].qos.qci);
    printf("║    IP Address  : %d.%d.%d.%d                              ║\n",
            ue_ctx.bearer[ue_ctx.default_bearer_id].pdn_addr.addr[0],
            ue_ctx.bearer[ue_ctx.default_bearer_id].pdn_addr.addr[1],
            ue_ctx.bearer[ue_ctx.default_bearer_id].pdn_addr.addr[2],
            ue_ctx.bearer[ue_ctx.default_bearer_id].pdn_addr.addr[3]);
    printf("║    APN         : %s                               ║\n",
            ue_ctx.bearer[ue_ctx.default_bearer_id].apn.apn_str);
    printf("║                                                             ║\n");
    printf("║  ★ UE can now send/receive IP data via EPS bearer ★       ║\n");
    printf("║                                                             ║\n");
    printf("╚═══════════════════════════════════════════════════════════════╝\n");

    return LTE_SUCCESS;
}
