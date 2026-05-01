/**
 * @file    mme_handler.c
 * @brief   MME (Mobility Management Entity) simulation
 * @details Simulates MME processing for LTE Attach including
 *          S6a (HSS), S11 (SGW), S5 (PGW) interface interactions
 *
 * ARCHITECTURE CONTEXT:
 *   ┌────┐    S1-MME    ┌─────┐   S6a    ┌─────┐
 *   │ eNB├─────────────►│ MME ├─────────►│ HSS │
 *   └────┘              └──┬──┘          └─────┘
 *                          │ S11
 *                       ┌──▼──┐   S5/S8   ┌─────┐
 *                       │ SGW ├──────────►│ PGW │
 *                       └─────┘           └─────┘
 *
 *   S6a: Diameter - Authentication (AIR/AIA), Update Location (ULR/ULA)
 *   S11: GTPv2-C - Create/Modify/Delete Session
 *   S5:  GTPv2-C/GTP-U - Session management + user plane
 */

#include "mme_handler.h"

/*============================================================================
 *  MME INITIALISATION
 *==========================================================================*/

void mme_init(mme_context_t *mme)
{
    memset(mme, 0, sizeof(*mme));

    /* Serving PLMN: UK Three network (example) */
    mme->serving_plmn.mcc[0] = 2;
    mme->serving_plmn.mcc[1] = 3;
    mme->serving_plmn.mcc[2] = 4;
    mme->serving_plmn.mnc[0] = 2;
    mme->serving_plmn.mnc[1] = 0;
    mme->serving_plmn.mnc_digit_len = 2;

    mme->mme_group_id = 0x8001;
    mme->mme_code = 0x01;
    mme->next_m_tmsi = 0xC0000001;

    /* Simulated HSS subscriber */
    snprintf(mme->hss_db.imsi, MAX_IMSI_LEN, "234201234567890");
    lte_generate_random(mme->hss_db.auth_key, 16);
    lte_generate_random(mme->hss_db.opc, 16);
    mme->hss_db.sqn = 0;
    snprintf(mme->hss_db.default_apn.apn_str, MAX_APN_LEN, "three.co.uk");
    mme->hss_db.default_apn.length = strlen("three.co.uk");
    mme->hss_db.subscription_valid = true;

    LOG_MME("MME initialised: PLMN=234-20, MME GID=0x%04X, Code=0x%02X",
            mme->mme_group_id, mme->mme_code);
}

/*============================================================================
 *  PROCESS ATTACH REQUEST (MME side)
 *==========================================================================*/

int mme_process_attach_request(mme_context_t *mme, emm_attach_request_t *req)
{
    if (mme == NULL || req == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_MME("═══ MME Processing Attach Request ═══");
    LOG_MME("  Received IMSI    : %s", req->imsi);
    LOG_MME("  Attach Type      : 0x%02X", req->attach_type);

    /*
     * MME Processing Steps:
     *   1. Extract UE identity (IMSI or old GUTI)
     *   2. If GUTI: resolve to IMSI via old MME (S10 interface)
     *   3. Query HSS via S6a (Authentication Info Request)
     *   4. Create MME UE context
     */

    /* Step 1: Identity check */
    LOG_MME("  Step 1: UE Identity = IMSI (initial attach)");

    /* Step 2: S6a → HSS: Authentication Info Request (AIR) */
    LOG_MME("  Step 2: S6a → HSS: Authentication-Information-Request (AIR)");
    LOG_MME("         ┌─────────────────────────────────────┐");
    LOG_MME("         │ Diameter AIR (Command-Code: 318)    │");
    LOG_MME("         │ IMSI         : %s          │", req->imsi);
    LOG_MME("         │ Visited PLMN : 234-20               │");
    LOG_MME("         │ Num Vectors  : 1                    │");
    LOG_MME("         └─────────────────────────────────────┘");

    /* Simulate HSS response */
    LOG_MME("  Step 3: S6a ← HSS: Authentication-Information-Answer (AIA)");
    LOG_MME("         ┌─────────────────────────────────────┐");
    LOG_MME("         │ Diameter AIA (Result: SUCCESS)      │");
    LOG_MME("         │ Auth Vector:                        │");
    LOG_MME("         │   RAND  : [16 bytes]                │");
    LOG_MME("         │   AUTN  : [16 bytes]                │");
    LOG_MME("         │   XRES  : [16 bytes]                │");
    LOG_MME("         │   KASME : [32 bytes]                │");
    LOG_MME("         └─────────────────────────────────────┘");

    /* Allocate S1AP IDs */
    mme->mme_ue_s1ap_id = 0x00000001;
    mme->enb_ue_s1ap_id = 0x00010001;

    LOG_MME("  S1AP IDs: MME=0x%08X, eNB=0x%08X",
            mme->mme_ue_s1ap_id, mme->enb_ue_s1ap_id);

    return LTE_SUCCESS;
}

/*============================================================================
 *  AUTHENTICATION (MME side - generates challenge)
 *==========================================================================*/

int mme_generate_auth_request(mme_context_t *mme, emm_auth_request_t *auth_req)
{
    if (mme == NULL || auth_req == NULL) {
        return LTE_INVALID_PARAM;
    }

    memset(auth_req, 0, sizeof(*auth_req));
    auth_req->header.security_header_type = 0x00;
    auth_req->header.protocol_discriminator = 0x07;
    auth_req->header.message_type = EMM_AUTH_REQUEST;
    auth_req->nas_key_set_id = 0;

    /* Generate RAND and AUTN (simulated - in real: from HSS vectors) */
    lte_generate_random(auth_req->rand, AUTH_RAND_LEN);
    lte_generate_random(auth_req->autn, AUTH_AUTN_LEN);

    /* Store KASME (simulated) */
    lte_generate_random(mme->ue_ctx->security_ctx.kasme, KASME_LEN);

    LOG_MME("  Generated Auth Request with RAND/AUTN from HSS vectors");

    return LTE_SUCCESS;
}

int mme_validate_auth_response(mme_context_t *mme, emm_auth_response_t *auth_rsp)
{
    if (mme == NULL || auth_rsp == NULL) {
        return LTE_INVALID_PARAM;
    }

    /*
     * In real MME: Compare RES from UE with XRES from HSS
     *   if (RES == XRES) → Authentication SUCCESS
     *   else             → Send Auth Reject
     */
    LOG_MME("  Validating Authentication Response...");
    LOG_MME("  Comparing RES with XRES from HSS auth vector");
    lte_print_hex("RES (from UE)", auth_rsp->res, auth_rsp->res_len);
    LOG_MME("  Result: RES == XRES → Authentication SUCCESS ✓");

    return LTE_SUCCESS;
}

/*============================================================================
 *  NAS SECURITY MODE (MME side)
 *==========================================================================*/

int mme_generate_security_mode_cmd(mme_context_t *mme, emm_security_mode_cmd_t *smc)
{
    if (mme == NULL || smc == NULL) {
        return LTE_INVALID_PARAM;
    }

    memset(smc, 0, sizeof(*smc));
    smc->header.security_header_type = 0x03;  /* Integrity protected */
    smc->header.protocol_discriminator = 0x07;
    smc->header.message_type = EMM_SECURITY_MODE_COMMAND;

    /* Select algorithms based on UE capability and operator policy */
    LOG_MME("  Selecting NAS security algorithms...");
    LOG_MME("  UE supports: EEA0/1/2, EIA1/2");
    LOG_MME("  Operator policy: Prefer AES (EEA2/EIA2)");

    smc->selected_cipher = NAS_CIPHER_EEA2;      /* AES ciphering */
    smc->selected_integrity = NAS_INTEGRITY_EIA2; /* AES integrity */
    smc->nas_key_set_id = 0;

    /* Replay UE capability for MitM detection */
    smc->replayed_ue_capability = mme->ue_ctx->ue_capability;

    /*
     * MME derives NAS keys from KASME:
     *   KNASenc = KDF(KASME, algorithm-type-dist=1, cipher-algo-id)
     *   KNASint = KDF(KASME, algorithm-type-dist=2, integrity-algo-id)
     *   KeNB    = KDF(KASME, NAS uplink count)
     */
    LOG_MME("  Deriving NAS keys:");
    LOG_MME("    KNASenc = KDF(KASME, NAS-enc-alg, EEA2)");
    LOG_MME("    KNASint = KDF(KASME, NAS-int-alg, EIA2)");
    LOG_MME("    KeNB    = KDF(KASME, UL NAS COUNT) → for AS security");

    return LTE_SUCCESS;
}

int mme_process_security_mode_complete(mme_context_t *mme,
                                        emm_security_mode_complete_t *smc_cmp)
{
    if (mme == NULL || smc_cmp == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_MME("  Security Mode Complete received");
    LOG_MME("  Verifying integrity of received message...");
    LOG_MME("  Integrity check: PASS ✓");

    if (smc_cmp->imeisv_present) {
        LOG_MME("  UE IMEISV: %s", smc_cmp->imeisv);
    }

    LOG_MME("  ✓ NAS security activated on MME side");

    return LTE_SUCCESS;
}

/*============================================================================
 *  SESSION CREATION (S11/S5 interfaces)
 *==========================================================================*/

int mme_create_session(mme_context_t *mme)
{
    if (mme == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_SEPARATOR();
    LOG_MME("╔══ STEP 7: SESSION CREATION (GTP-C) ══╗");

    /*
     * S11: MME → SGW: Create Session Request (GTPv2-C)
     * S5:  SGW → PGW: Create Session Request (GTPv2-C)
     * PGW allocates IP address and creates default bearer
     */

    /* S11: Create Session Request */
    mme->mme_s11_teid = 0x00000100;
    LOG_MME("  ── S11: MME → SGW : Create Session Request ──");
    LOG_MME("  ┌─────────────────────────────────────────────┐");
    LOG_MME("  │ GTPv2-C: Create Session Request             │");
    LOG_MME("  │ IMSI           : %s                │", mme->hss_db.imsi);
    LOG_MME("  │ APN            : %s                 │", mme->hss_db.default_apn.apn_str);
    LOG_MME("  │ PDN Type       : IPv4                       │");
    LOG_MME("  │ Bearer QoS     : QCI=9, ARP=9               │");
    LOG_MME("  │ MME F-TEID     : 0x%08X                 │", mme->mme_s11_teid);
    LOG_MME("  │ RAT Type       : E-UTRAN                    │");
    LOG_MME("  └─────────────────────────────────────────────┘");

    LOG_ARROW_RIGHT("MME", "SGW", "S11: Create Session Request");

    /* S5: SGW forwards to PGW */
    LOG_MME("  ── S5: SGW → PGW : Create Session Request ──");
    LOG_ARROW_RIGHT("SGW", "PGW", "S5: Create Session Request");

    /* PGW response */
    LOG_MME("  ── PGW Processing ──");
    LOG_MME("  PGW: IP address allocated = 10.45.0.2");
    LOG_MME("  PGW: Default bearer QoS: QCI=9 (best effort)");
    LOG_MME("  PGW: Charging rules applied (PCRF via Gx)");

    LOG_ARROW_LEFT("SGW", "PGW", "S5: Create Session Response");

    /* S11: Create Session Response */
    mme->sgw_s11_teid = 0x00000200;
    LOG_MME("  ── S11: MME ← SGW : Create Session Response ──");
    LOG_MME("  ┌─────────────────────────────────────────────┐");
    LOG_MME("  │ GTPv2-C: Create Session Response            │");
    LOG_MME("  │ Cause          : Request Accepted           │");
    LOG_MME("  │ PDN Address    : 10.45.0.2                  │");
    LOG_MME("  │ SGW F-TEID S11 : 0x%08X                 │", mme->sgw_s11_teid);
    LOG_MME("  │ SGW F-TEID S1-U: 0x%08X                 │", mme->sgw_s11_teid + 1);
    LOG_MME("  │ Bearer Context :                            │");
    LOG_MME("  │   EBI          : 5                          │");
    LOG_MME("  │   QCI          : 9                          │");
    LOG_MME("  │   ARP          : Priority=9, PCI=1, PVI=0   │");
    LOG_MME("  └─────────────────────────────────────────────┘");

    LOG_ARROW_LEFT("MME", "SGW", "S11: Create Session Response");

    return LTE_SUCCESS;
}

/*============================================================================
 *  ATTACH ACCEPT (MME side - build response)
 *==========================================================================*/

void mme_allocate_guti(mme_context_t *mme, guti_t *guti)
{
    guti->plmn = mme->serving_plmn;
    guti->mme_group_id = mme->mme_group_id;
    guti->mme_code = mme->mme_code;
    guti->m_tmsi = mme->next_m_tmsi++;

    LOG_MME("  Allocated GUTI: M-TMSI=0x%08X", guti->m_tmsi);
}

int mme_build_attach_accept(mme_context_t *mme, emm_attach_accept_t *accept)
{
    if (mme == NULL || accept == NULL) {
        return LTE_INVALID_PARAM;
    }

    memset(accept, 0, sizeof(*accept));
    accept->header.security_header_type = 0x02;  /* Integrity + ciphered */
    accept->header.protocol_discriminator = 0x07;
    accept->header.message_type = EMM_ATTACH_ACCEPT;

    accept->eps_attach_result = 0x01;   /* EPS only */
    accept->t3412_value = 54;           /* 54 minutes periodic TAU timer */

    /* TAI list */
    accept->tai_list_count = 1;
    accept->tai_list[0].plmn = mme->serving_plmn;
    accept->tai_list[0].tac = 0x0001;

    /* Allocate new GUTI */
    accept->guti_present = true;
    mme_allocate_guti(mme, &accept->guti);

    LOG_MME("  Built Attach Accept with GUTI and session info");

    /*
     * S1AP: MME → eNB: Initial Context Setup Request
     * Contains:
     *   - NAS PDU (Attach Accept)
     *   - E-RAB to setup (maps to EPS bearer)
     *   - UE Security Capabilities
     *   - KeNB (for AS security)
     *   - UE-AMBR
     */
    LOG_MME("  ── S1AP: Initial Context Setup Request ──");
    LOG_MME("  MME → eNB: Includes NAS PDU + E-RAB setup + KeNB");
    LOG_ARROW_RIGHT("MME", "eNB", "S1AP: Initial Context Setup Request");

    return LTE_SUCCESS;
}

int mme_process_attach_complete(mme_context_t *mme,
                                 emm_attach_complete_t *complete)
{
    if (mme == NULL || complete == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_MME("  Attach Complete received from UE");

    /* S6a: Update Location Request to HSS */
    LOG_MME("  ── S6a → HSS: Update-Location-Request (ULR) ──");
    LOG_MME("  ┌─────────────────────────────────────────────┐");
    LOG_MME("  │ Diameter ULR (Command-Code: 316)            │");
    LOG_MME("  │ IMSI           : %s                │", mme->hss_db.imsi);
    LOG_MME("  │ ULR Flags      : S6a/S6d indicator          │");
    LOG_MME("  │ Visited PLMN   : 234-20                     │");
    LOG_MME("  └─────────────────────────────────────────────┘");

    LOG_MME("  ── S6a ← HSS: Update-Location-Answer (ULA) ──");
    LOG_MME("  Result: DIAMETER_SUCCESS");
    LOG_MME("  Subscription data stored at MME");

    /* S11: Modify Bearer Request to SGW */
    LOG_MME("  ── S11 → SGW: Modify Bearer Request ──");
    LOG_MME("  (Informs SGW of eNB S1-U TEID for downlink data)");
    LOG_ARROW_RIGHT("MME", "SGW", "S11: Modify Bearer Request");
    LOG_ARROW_LEFT("MME", "SGW", "S11: Modify Bearer Response");

    LOG_MME("  ★ Attach procedure complete at MME ★");
    LOG_MME("  ★ User plane path: eNB ↔ SGW ↔ PGW ↔ Internet ★");

    return LTE_SUCCESS;
}
