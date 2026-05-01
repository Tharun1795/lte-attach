/**
 * @file    emm_handler.c
 * @brief   EMM (EPS Mobility Management) layer implementation
 * @details Implements NAS EMM procedures per 3GPP TS 24.301
 *
 * LAYER CONTEXT:
 *   EMM is the upper NAS sublayer responsible for:
 *   - Attach / Detach / TAU procedures
 *   - Authentication (AKA)
 *   - NAS Security (Ciphering + Integrity)
 *   - Identity management (IMSI, GUTI)
 *
 *   EMM ←→ ESM: ESM messages are piggybacked inside EMM messages
 *   EMM ←→ RRC: NAS PDUs transported via RRC UL/DL Info Transfer
 *
 * STATE MACHINE (TS 24.301 Section 5.1.3.4):
 *   EMM-DEREGISTERED → (Attach Req) → EMM-REGISTERED-INITIATED
 *   EMM-REGISTERED-INITIATED → (Attach Accept) → EMM-REGISTERED
 */

#include "emm_handler.h"

/*============================================================================
 *  EMM STATE MANAGEMENT
 *==========================================================================*/

void emm_set_state(ue_context_t *ctx, emm_state_t new_state)
{
    emm_state_t old_state = ctx->emm_state;
    ctx->emm_state = new_state;
    LOG_NAS("EMM State Transition: %s → %s",
            emm_state_to_str(old_state), emm_state_to_str(new_state));
}

/*============================================================================
 *  ATTACH REQUEST (TS 24.301 Section 8.2.4)
 *  UE → MME: First NAS message, piggybacked in RRC Connection Setup Complete
 *==========================================================================*/

int emm_build_attach_request(ue_context_t *ctx, emm_attach_request_t *msg)
{
    if (ctx == NULL || msg == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_SEPARATOR();
    LOG_NAS("╔══ STEP 4: NAS ATTACH REQUEST ══╗");

    memset(msg, 0, sizeof(*msg));

    /* NAS Header - sent in plain text (no security context yet) */
    msg->header.security_header_type = 0x00;  /* Plain NAS */
    msg->header.protocol_discriminator = 0x07; /* EMM */
    msg->header.message_type = EMM_ATTACH_REQUEST;

    /* EPS attach type */
    msg->attach_type = ctx->attach_type;

    /* UE Identity - IMSI (no GUTI for initial attach) */
    snprintf(msg->imsi, MAX_IMSI_LEN, "%s", ctx->imsi);
    msg->old_guti_valid = ctx->guti_valid;
    if (ctx->guti_valid) {
        memcpy(&msg->old_guti, &ctx->guti, sizeof(guti_t));
    }

    /* UE Network Capability */
    msg->ue_capability = ctx->ue_capability;

    /* Last visited TAI */
    msg->last_visited_tai = ctx->tai_list[0];

    /* DRX parameter */
    msg->drx_param = 0x00; /* No specific DRX */

    /* Log the constructed message */
    LOG_NAS("  ┌─────────────────────────────────────────────┐");
    LOG_NAS("  │ NAS: ATTACH REQUEST (Message Type: 0x%02X)   │",
            msg->header.message_type);
    LOG_NAS("  ├─────────────────────────────────────────────┤");
    LOG_NAS("  │ Security Header : Plain NAS (0x00)          │");
    LOG_NAS("  │ Protocol Disc.  : EMM (0x07)                │");
    LOG_NAS("  │ Attach Type     : %s     │",
            msg->attach_type == EPS_ATTACH_TYPE_COMBINED ?
            "Combined EPS/IMSI (0x02)" : "EPS only (0x01)      ");
    LOG_NAS("  │ IMSI            : %s              │", msg->imsi);
    LOG_NAS("  │ UE Capability   : EEA0/EEA1/EEA2, EIA1/EIA2│");
    LOG_NAS("  │ ESM Container   : PDN Connectivity Request  │");
    LOG_NAS("  │ Last TAI        : MCC/MNC + TAC             │");
    LOG_NAS("  └─────────────────────────────────────────────┘");

    /* Transition state */
    emm_set_state(ctx, EMM_STATE_REG_INITIATED);

    LOG_ARROW_RIGHT("UE", "MME", "NAS: Attach Request (via S1AP Initial UE Message)");

    return LTE_SUCCESS;
}

/*============================================================================
 *  AUTHENTICATION (TS 24.301 Section 5.4.2 / TS 33.401 AKA)
 *==========================================================================*/

int emm_process_auth_request(ue_context_t *ctx,
                              emm_auth_request_t *auth_req,
                              emm_auth_response_t *auth_rsp)
{
    if (ctx == NULL || auth_req == NULL || auth_rsp == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_SEPARATOR();
    LOG_NAS("╔══ STEP 5: AUTHENTICATION ══╗");

    LOG_ARROW_LEFT("UE", "MME", "NAS: Authentication Request");

    LOG_NAS("  ┌─────────────────────────────────────────────┐");
    LOG_NAS("  │ NAS: AUTHENTICATION REQUEST (0x%02X)         │",
            auth_req->header.message_type);
    LOG_NAS("  ├─────────────────────────────────────────────┤");
    LOG_NAS("  │ NAS Key Set ID  : %d (identifies KASME)     │",
            auth_req->nas_key_set_id);
    LOG_NAS("  │ RAND (16 bytes) : Challenge from network    │");
    LOG_NAS("  │ AUTN (16 bytes) : Auth Token (SQN⊕AK‖AMF‖MAC)│");
    LOG_NAS("  └─────────────────────────────────────────────┘");

    lte_print_hex("RAND", auth_req->rand, AUTH_RAND_LEN);
    lte_print_hex("AUTN", auth_req->autn, AUTH_AUTN_LEN);

    /* Store auth vectors */
    memcpy(ctx->auth_rand, auth_req->rand, AUTH_RAND_LEN);
    memcpy(ctx->auth_autn, auth_req->autn, AUTH_AUTN_LEN);

    /*
     * USIM AKA computation (TS 33.401):
     *   1. USIM verifies AUTN → validates network authenticity
     *   2. USIM computes RES = f2(K, RAND)
     *   3. USIM derives CK = f3(K, RAND), IK = f4(K, RAND)
     *   4. KASME = KDF(CK, IK, SN_ID, SQN⊕AK)
     *
     * Here we simulate with random RES for educational purposes.
     */
    LOG_NAS("");
    LOG_NAS("  ── UE USIM Processing (EPS AKA - TS 33.401) ──");
    LOG_NAS("  1. Verify AUTN → Network authenticated ✓");
    LOG_NAS("  2. Compute RES  = f2(K, RAND)");
    LOG_NAS("  3. Compute CK   = f3(K, RAND)");
    LOG_NAS("  4. Compute IK   = f4(K, RAND)");
    LOG_NAS("  5. Derive KASME = KDF(CK, IK, SN_ID, SQN⊕AK)");

    /* Simulated RES generation */
    lte_generate_random(ctx->auth_res, AUTH_RES_LEN);

    /* Build Authentication Response */
    memset(auth_rsp, 0, sizeof(*auth_rsp));
    auth_rsp->header.security_header_type = 0x00;
    auth_rsp->header.protocol_discriminator = 0x07;
    auth_rsp->header.message_type = EMM_AUTH_RESPONSE;
    memcpy(auth_rsp->res, ctx->auth_res, AUTH_RES_LEN);
    auth_rsp->res_len = AUTH_RES_LEN;

    LOG_NAS("");
    LOG_NAS("  ┌─────────────────────────────────────────────┐");
    LOG_NAS("  │ NAS: AUTHENTICATION RESPONSE (0x%02X)        │",
            auth_rsp->header.message_type);
    LOG_NAS("  ├─────────────────────────────────────────────┤");
    LOG_NAS("  │ RES (16 bytes)  : Response to RAND challenge│");
    LOG_NAS("  └─────────────────────────────────────────────┘");
    lte_print_hex("RES", auth_rsp->res, auth_rsp->res_len);

    LOG_ARROW_RIGHT("UE", "MME", "NAS: Authentication Response");

    return LTE_SUCCESS;
}

/*============================================================================
 *  NAS SECURITY MODE (TS 24.301 Section 5.4.3)
 *==========================================================================*/

int emm_process_security_mode_cmd(ue_context_t *ctx,
                                   emm_security_mode_cmd_t *smc,
                                   emm_security_mode_complete_t *smc_cmp)
{
    if (ctx == NULL || smc == NULL || smc_cmp == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_SEPARATOR();
    LOG_NAS("╔══ STEP 6: NAS SECURITY MODE ══╗");

    LOG_ARROW_LEFT("UE", "MME", "NAS: Security Mode Command");

    LOG_NAS("  ┌─────────────────────────────────────────────┐");
    LOG_NAS("  │ NAS: SECURITY MODE COMMAND (0x%02X)          │",
            smc->header.message_type);
    LOG_NAS("  ├─────────────────────────────────────────────┤");
    LOG_NAS("  │ Selected Cipher : EEA%d (%s)                │",
            smc->selected_cipher,
            smc->selected_cipher == NAS_CIPHER_EEA0 ? "NULL  " :
            smc->selected_cipher == NAS_CIPHER_EEA1 ? "SNOW3G" :
            smc->selected_cipher == NAS_CIPHER_EEA2 ? "AES   " : "ZUC   ");
    LOG_NAS("  │ Selected Integr.: EIA%d (%s)                │",
            smc->selected_integrity,
            smc->selected_integrity == NAS_INTEGRITY_EIA1 ? "SNOW3G" :
            smc->selected_integrity == NAS_INTEGRITY_EIA2 ? "AES   " : "ZUC   ");
    LOG_NAS("  │ NAS Key Set ID  : %d                         │",
            smc->nas_key_set_id);
    LOG_NAS("  │ Replayed UE Cap.: Verified against original │");
    LOG_NAS("  └─────────────────────────────────────────────┘");

    /*
     * UE Processing (TS 24.301 Section 5.4.3.3):
     *   1. Check integrity of SMC using NAS integrity key (KNASint)
     *   2. Verify replayed UE capabilities match what was sent
     *   3. If valid: derive NAS keys from KASME
     *   4. Apply selected algorithms
     */
    LOG_NAS("");
    LOG_NAS("  ── UE NAS Security Activation ──");
    LOG_NAS("  1. Verify SMC integrity (MAC check) ✓");
    LOG_NAS("  2. Verify replayed UE capability matches ✓");
    LOG_NAS("  3. Derive KNASenc from KASME (for ciphering)");
    LOG_NAS("  4. Derive KNASint from KASME (for integrity)");
    LOG_NAS("  5. Activate NAS security context");

    /* Apply security context */
    ctx->security_ctx.cipher_algo = smc->selected_cipher;
    ctx->security_ctx.integrity_algo = smc->selected_integrity;
    ctx->security_ctx.is_valid = true;

    /* Simulate key derivation */
    lte_generate_random(ctx->security_ctx.nas_enc_key, NAS_KEY_LEN);
    lte_generate_random(ctx->security_ctx.nas_int_key, NAS_KEY_LEN);

    lte_print_hex("KNASenc", ctx->security_ctx.nas_enc_key, NAS_KEY_LEN);
    lte_print_hex("KNASint", ctx->security_ctx.nas_int_key, NAS_KEY_LEN);

    /* Build Security Mode Complete */
    memset(smc_cmp, 0, sizeof(*smc_cmp));
    smc_cmp->header.security_header_type = 0x03; /* Integrity + ciphered */
    smc_cmp->header.protocol_discriminator = 0x07;
    smc_cmp->header.message_type = EMM_SECURITY_MODE_COMPLETE;
    smc_cmp->imeisv_present = true;
    snprintf(smc_cmp->imeisv, sizeof(smc_cmp->imeisv), "35890106789012301");

    LOG_NAS("");
    LOG_NAS("  ┌─────────────────────────────────────────────┐");
    LOG_NAS("  │ NAS: SECURITY MODE COMPLETE (0x%02X)         │",
            smc_cmp->header.message_type);
    LOG_NAS("  ├─────────────────────────────────────────────┤");
    LOG_NAS("  │ Security Header : Integrity + Ciphered (0x03)│");
    LOG_NAS("  │ IMEISV          : %s    │", smc_cmp->imeisv);
    LOG_NAS("  │ ★ First NAS message with security ★        │");
    LOG_NAS("  └─────────────────────────────────────────────┘");

    LOG_ARROW_RIGHT("UE", "MME", "NAS: Security Mode Complete");
    LOG_NAS("  ✓ NAS signalling now integrity protected + ciphered");

    return LTE_SUCCESS;
}

/*============================================================================
 *  ATTACH ACCEPT (TS 24.301 Section 8.2.1)
 *==========================================================================*/

int emm_process_attach_accept(ue_context_t *ctx, emm_attach_accept_t *accept)
{
    if (ctx == NULL || accept == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_SEPARATOR();
    LOG_NAS("╔══ STEP 8: NAS ATTACH ACCEPT ══╗");

    LOG_ARROW_LEFT("UE", "MME", "NAS: Attach Accept (via S1AP)");

    LOG_NAS("  ┌─────────────────────────────────────────────┐");
    LOG_NAS("  │ NAS: ATTACH ACCEPT (0x%02X)                  │",
            accept->header.message_type);
    LOG_NAS("  ├─────────────────────────────────────────────┤");
    LOG_NAS("  │ EPS Attach Result: EPS only                 │");
    LOG_NAS("  │ T3412 (TAU Timer): %d min                   │",
            accept->t3412_value);
    LOG_NAS("  │ TAI List         : %d TAIs                   │",
            accept->tai_list_count);

    if (accept->guti_present) {
        LOG_NAS("  │ New GUTI         :                          │");
        LOG_NAS("  │   PLMN  : %d%d%d-%d%d                        │",
                accept->guti.plmn.mcc[0], accept->guti.plmn.mcc[1],
                accept->guti.plmn.mcc[2],
                accept->guti.plmn.mnc[0], accept->guti.plmn.mnc[1]);
        LOG_NAS("  │   MME GID: 0x%04X  Code: 0x%02X              │",
                accept->guti.mme_group_id, accept->guti.mme_code);
        LOG_NAS("  │   M-TMSI : 0x%08X                     │",
                accept->guti.m_tmsi);
    }

    LOG_NAS("  │ ESM Container   : Activate Default Bearer Req│");
    LOG_NAS("  └─────────────────────────────────────────────┘");

    /* Update GUTI */
    if (accept->guti_present) {
        memcpy(&ctx->guti, &accept->guti, sizeof(guti_t));
        ctx->guti_valid = true;
        LOG_NAS("  ✓ GUTI stored - will use for subsequent procedures");
    }

    /* Update TAI list */
    ctx->tai_list_count = accept->tai_list_count;
    for (uint8_t i = 0; i < accept->tai_list_count; i++) {
        ctx->tai_list[i] = accept->tai_list[i];
    }

    return LTE_SUCCESS;
}

/*============================================================================
 *  ATTACH COMPLETE (TS 24.301 Section 8.2.2)
 *==========================================================================*/

int emm_build_attach_complete(ue_context_t *ctx, emm_attach_complete_t *msg)
{
    if (ctx == NULL || msg == NULL) {
        return LTE_INVALID_PARAM;
    }

    LOG_SEPARATOR();
    LOG_NAS("╔══ STEP 10: NAS ATTACH COMPLETE ══╗");

    memset(msg, 0, sizeof(*msg));
    msg->header.security_header_type = 0x02;  /* Integrity + ciphered */
    msg->header.protocol_discriminator = 0x07;
    msg->header.message_type = EMM_ATTACH_COMPLETE;

    LOG_NAS("  ┌─────────────────────────────────────────────┐");
    LOG_NAS("  │ NAS: ATTACH COMPLETE (0x%02X)                │",
            msg->header.message_type);
    LOG_NAS("  ├─────────────────────────────────────────────┤");
    LOG_NAS("  │ Security Header : Integrity + Ciphered      │");
    LOG_NAS("  │ ESM Container   : Activate Default Bearer Acc│");
    LOG_NAS("  └─────────────────────────────────────────────┘");

    /* Final state transition */
    emm_set_state(ctx, EMM_STATE_REGISTERED);

    LOG_ARROW_RIGHT("UE", "MME", "NAS: Attach Complete + Activate Default Bearer Accept");

    LOG_NAS("  ★ UE is now REGISTERED on the network ★");
    LOG_NAS("  ★ Default EPS bearer is ACTIVE          ★");
    LOG_NAS("  ★ UE can now send/receive user data     ★");

    return LTE_SUCCESS;
}
