/**
 * @file    rrc_handler.h
 * @brief   RRC (Radio Resource Control) layer interface
 * @details Implements TS 36.331 RRC connection procedures
 *          Handles: Connection Request/Setup/Complete, UL/DL Info Transfer,
 *          RRC Security Mode, Connection Reconfiguration
 */

#ifndef RRC_HANDLER_H
#define RRC_HANDLER_H

#include "lte_common.h"

/*============================================================================
 *  RRC PDU STRUCTURES
 *==========================================================================*/

/** RRC Connection Request (TS 36.331 Section 6.2.2) */
typedef struct {
    rrc_msg_type_t  msg_type;
    uint64_t        ue_identity;        /* Random value or S-TMSI */
    uint8_t         establishment_cause; /* mo-signalling, mo-data, etc. */
} rrc_conn_request_t;

/** RRC Connection Setup (TS 36.331 Section 6.2.2) */
typedef struct {
    rrc_msg_type_t  msg_type;
    uint16_t        c_rnti;
    uint8_t         srb1_config;        /* SRB1 logical channel config */
    uint8_t         mac_config;         /* MAC main config */
    uint8_t         phy_config;         /* Physical config dedicated */
} rrc_conn_setup_t;

/** RRC Connection Setup Complete (TS 36.331 Section 6.2.2) */
typedef struct {
    rrc_msg_type_t  msg_type;
    plmn_id_t       selected_plmn;
    uint8_t         *nas_pdu;           /* Piggybacked NAS message */
    uint16_t        nas_pdu_len;
} rrc_conn_setup_complete_t;

/** RRC Connection Reconfiguration (TS 36.331 Section 5.3.5) */
typedef struct {
    rrc_msg_type_t  msg_type;
    bool            meas_config_present;
    bool            mob_control_present;
    bool            radio_resource_config_present;
    uint8_t         drb_to_add_count;
    uint8_t         drb_ids[8];
    uint8_t         *nas_pdu;
    uint16_t        nas_pdu_len;
} rrc_conn_reconfig_t;

/*============================================================================
 *  RRC LAYER API
 *==========================================================================*/

/**
 * @brief  Initiate RRC Connection Request (UE → eNB)
 * @param  ctx  UE context
 * @return LTE_SUCCESS or error code
 */
int rrc_send_connection_request(ue_context_t *ctx);

/**
 * @brief  Process RRC Connection Setup from eNB (eNB → UE)
 * @param  ctx    UE context
 * @param  setup  RRC Connection Setup message
 * @return LTE_SUCCESS or error code
 */
int rrc_process_connection_setup(ue_context_t *ctx, rrc_conn_setup_t *setup);

/**
 * @brief  Send RRC Connection Setup Complete with piggybacked NAS (UE → eNB)
 * @param  ctx      UE context
 * @param  nas_pdu  NAS PDU to piggyback
 * @param  nas_len  NAS PDU length
 * @return LTE_SUCCESS or error code
 */
int rrc_send_connection_setup_complete(ue_context_t *ctx,
                                       uint8_t *nas_pdu, uint16_t nas_len);

/**
 * @brief  Transfer uplink NAS message via RRC (UE → eNB → MME)
 * @param  ctx      UE context
 * @param  nas_pdu  NAS PDU
 * @param  nas_len  Length
 * @return LTE_SUCCESS or error code
 */
int rrc_send_ul_info_transfer(ue_context_t *ctx,
                               uint8_t *nas_pdu, uint16_t nas_len);

/**
 * @brief  Process downlink NAS message via RRC (MME → eNB → UE)
 * @param  ctx      UE context
 * @param  nas_pdu  NAS PDU received
 * @param  nas_len  Length
 * @return LTE_SUCCESS or error code
 */
int rrc_process_dl_info_transfer(ue_context_t *ctx,
                                  uint8_t *nas_pdu, uint16_t nas_len);

/**
 * @brief  Process RRC Connection Reconfiguration (for DRB setup)
 * @param  ctx     UE context
 * @param  reconfig  Reconfiguration message
 * @return LTE_SUCCESS or error code
 */
int rrc_process_connection_reconfiguration(ue_context_t *ctx,
                                            rrc_conn_reconfig_t *reconfig);

/**
 * @brief  Send RRC Connection Reconfiguration Complete
 * @param  ctx  UE context
 * @return LTE_SUCCESS or error code
 */
int rrc_send_connection_reconfig_complete(ue_context_t *ctx);

#endif /* RRC_HANDLER_H */
