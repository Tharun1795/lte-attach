/**
 * @file    utils.c
 * @brief   Common utility functions for LTE stack
 */

#include "lte_common.h"

void lte_print_hex(const char *label, const uint8_t *data, uint8_t len)
{
    printf("  %-20s: ", label);
    for (uint8_t i = 0; i < len; i++) {
        printf("%02X ", data[i]);
    }
    printf("\n");
}

void lte_generate_random(uint8_t *buf, uint8_t len)
{
    for (uint8_t i = 0; i < len; i++) {
        buf[i] = (uint8_t)(rand() & 0xFF);
    }
}

void lte_delay_ms(uint32_t ms)
{
    /* Simulated delay - in real stack this is timer based */
    (void)ms;
}

const char* emm_state_to_str(emm_state_t state)
{
    switch (state) {
        case EMM_STATE_DEREGISTERED:    return "EMM-DEREGISTERED";
        case EMM_STATE_REG_INITIATED:   return "EMM-REGISTERED-INITIATED";
        case EMM_STATE_REGISTERED:      return "EMM-REGISTERED";
        case EMM_STATE_DEREG_INITIATED: return "EMM-DEREGISTERED-INITIATED";
        case EMM_STATE_TAU_INITIATED:   return "EMM-TAU-INITIATED";
        case EMM_STATE_SERVICE_REQ_INIT:return "EMM-SERVICE-REQUEST-INIT";
        default:                        return "EMM-UNKNOWN";
    }
}

const char* rrc_state_to_str(rrc_state_t state)
{
    switch (state) {
        case RRC_IDLE:      return "RRC_IDLE";
        case RRC_CONNECTED: return "RRC_CONNECTED";
        default:            return "RRC_UNKNOWN";
    }
}

const char* emm_msg_type_to_str(emm_msg_type_t type)
{
    switch (type) {
        case EMM_ATTACH_REQUEST:        return "ATTACH REQUEST";
        case EMM_ATTACH_ACCEPT:         return "ATTACH ACCEPT";
        case EMM_ATTACH_COMPLETE:       return "ATTACH COMPLETE";
        case EMM_ATTACH_REJECT:         return "ATTACH REJECT";
        case EMM_AUTH_REQUEST:          return "AUTHENTICATION REQUEST";
        case EMM_AUTH_RESPONSE:         return "AUTHENTICATION RESPONSE";
        case EMM_AUTH_REJECT:           return "AUTHENTICATION REJECT";
        case EMM_SECURITY_MODE_COMMAND: return "SECURITY MODE COMMAND";
        case EMM_SECURITY_MODE_COMPLETE:return "SECURITY MODE COMPLETE";
        case EMM_SECURITY_MODE_REJECT:  return "SECURITY MODE REJECT";
        case EMM_IDENTITY_REQUEST:      return "IDENTITY REQUEST";
        case EMM_IDENTITY_RESPONSE:     return "IDENTITY RESPONSE";
        default:                        return "UNKNOWN EMM MSG";
    }
}
