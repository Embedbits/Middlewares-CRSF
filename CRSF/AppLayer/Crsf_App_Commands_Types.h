/**
 * \defgroup Crsf_App_Commands Crsf_App_Commands
 * \ingroup Crsf
 * \brief CRSF 0x32 direct commands module
 */

/**
 * \author Mr.Nobody
 * \file Crsf_App_Commands_Types.h
 * \ingroup Crsf_App_Commands
 * \brief CRSF 0x32 direct commands module global types definition
 *
 * This file contains the types definitions used across the module and are
 * available for other modules through Port file.
 *
 */

#ifndef APPLAYER_CRSF_APP_COMMANDS_TYPES_H
#define APPLAYER_CRSF_APP_COMMANDS_TYPES_H
/* ============================== INCLUDES ================================== */
#include "Crsf_Types.h"                     /* Common types of CRSF modules   */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/* ========================== EXPORTED MACROS =============================== */

/* ============================== TYPEDEFS ================================== */

/** \brief Result of command execution reported in Command ACK */
typedef enum
{
    CRSF_CMD_ACTION_NONE  = 0u, /**< Not a correct command or no function on that command */
    CRSF_CMD_ACTION_TAKEN = 1u  /**< Target already took action                           */
}   crsf_CmdAction_t;


/** \brief Direct command IDs (first byte of command payload) */
typedef enum
{
    CRSF_CMDID_FC           = 0x01u, /**< FC commands        */
    CRSF_CMDID_BLUETOOTH    = 0x03u, /**< Bluetooth commands */
    CRSF_CMDID_OSD          = 0x05u, /**< OSD commands       */
    CRSF_CMDID_VTX          = 0x08u, /**< VTX commands       */
    CRSF_CMDID_LED          = 0x09u, /**< LED commands       */
    CRSF_CMDID_GENERAL      = 0x0Au, /**< General commands   */
    CRSF_CMDID_CROSSFIRE    = 0x10u, /**< Crossfire commands */
    CRSF_CMDID_FLOW_CONTROL = 0x20u, /**< Flow control frame */
    CRSF_CMDID_SCREEN       = 0x22u, /**< Screen commands    */
    CRSF_CMDID_ACK          = 0xFFu  /**< Command ACK        */
}   crsf_CmdId_t;


/**
 * \brief Sub-command IDs (second byte of command payload)
 *
 * Values are shared between command IDs (eg. 0x01 is FC force disarm and
 * Bluetooth reset), the command ID selects the meaning.
 */
typedef enum
{
    CRSF_SUBCMD_FC_FORCE_DISARM             = 0x01u, /**< FC: Force disarm                    */
    CRSF_SUBCMD_FC_SCALE_CHANNEL            = 0x02u, /**< FC: Scale channel                   */
    CRSF_SUBCMD_BT_RESET                    = 0x01u, /**< Bluetooth: Reset                    */
    CRSF_SUBCMD_BT_ENABLE                   = 0x02u, /**< Bluetooth: Enable (uint8)           */
    CRSF_SUBCMD_BT_ECHO                     = 0x64u, /**< Bluetooth: Echo                     */
    CRSF_SUBCMD_OSD_SEND_BUTTONS            = 0x01u, /**< OSD: Send buttons (uint8 bitwise)   */
    CRSF_SUBCMD_VTX_SET_FREQUENCY           = 0x02u, /**< VTX: Set frequency (uint16 MHz)     */
    CRSF_SUBCMD_VTX_PITMODE_ON_POWER_UP     = 0x04u, /**< VTX: Enable pit mode on power up    */
    CRSF_SUBCMD_VTX_POWER_UP_FROM_PITMODE   = 0x05u, /**< VTX: Power up from pit mode         */
    CRSF_SUBCMD_VTX_SET_DYNAMIC_POWER       = 0x06u, /**< VTX: Set dynamic power (uint8 dBm)  */
    CRSF_SUBCMD_VTX_SET_POWER               = 0x08u, /**< VTX: Set power (uint8 dBm)          */
    CRSF_SUBCMD_LED_SET_DEFAULT             = 0x01u, /**< LED: Set to default                 */
    CRSF_SUBCMD_LED_OVERRIDE_COLOR          = 0x02u, /**< LED: Override color                 */
    CRSF_SUBCMD_LED_OVERRIDE_PULSE          = 0x03u, /**< LED: Override pulse                 */
    CRSF_SUBCMD_LED_OVERRIDE_BLINK          = 0x04u, /**< LED: Override blink                 */
    CRSF_SUBCMD_LED_OVERRIDE_SHIFT          = 0x05u, /**< LED: Override shift                 */
    CRSF_SUBCMD_GENERAL_SPEED_PROPOSAL      = 0x70u, /**< General: Protocol speed proposal    */
    CRSF_SUBCMD_GENERAL_SPEED_RESPONSE      = 0x71u, /**< General: Protocol speed response    */
    CRSF_SUBCMD_CRSF_BIND                   = 0x01u, /**< Crossfire: Set receiver in bind mode*/
    CRSF_SUBCMD_CRSF_CANCEL_BIND            = 0x02u, /**< Crossfire: Cancel bind mode         */
    CRSF_SUBCMD_CRSF_SET_BIND_ID            = 0x03u, /**< Crossfire: Set bind ID              */
    CRSF_SUBCMD_CRSF_MODEL_SELECTION        = 0x05u, /**< Crossfire: Model selection          */
    CRSF_SUBCMD_CRSF_CURRENT_MODEL_QUERY    = 0x06u, /**< Crossfire: Current model query      */
    CRSF_SUBCMD_CRSF_CURRENT_MODEL_REPLY    = 0x07u, /**< Crossfire: Current model reply      */
    CRSF_SUBCMD_FLOW_SUBSCRIBE              = 0x01u, /**< Flow control: Subscribe             */
    CRSF_SUBCMD_FLOW_UNSUBSCRIBE            = 0x02u, /**< Flow control: Unsubscribe           */
    CRSF_SUBCMD_SCREEN_POPUP_START          = 0x01u, /**< Screen: PopUp message start         */
    CRSF_SUBCMD_SCREEN_SELECTION_RETURN     = 0x02u  /**< Screen: Selection return value      */
}   crsf_SubCmdId_t;


/** \brief Received direct command passed to application */
typedef struct
{
    crsf_DeviceAddr_t     OrigAddr;     /**< Sender of the command                            */
    crsf_DeviceAddr_t     DestAddr;     /**< Destination (own address or broadcast)           */
    crsf_CmdId_t          CommandId;    /**< Command ID (eg. CRSF_CMDID_FC)                   */
    crsf_SubCmdId_t       SubCommandId; /**< Sub-command ID (eg. CRSF_SUBCMD_FC_FORCE_DISARM) */
    crsf_RawByte_t       *Data;         /**< Command data behind sub-command (without CRC)    */
    crsf_MsgLength_t      DataLen;      /**< Command data length                              */
}   crsf_Command_t;


/** \brief Command handler of application */
typedef crsf_CmdAction_t ( crsf_CommandCallback_t ) ( crsf_Command_t * const command );


/** \brief Configuration of one supported direct command */
typedef struct
{
    crsf_CmdId_t            CommandId;    /**< Command ID                     */
    crsf_SubCmdId_t         SubCommandId; /**< Sub-command ID                 */
    crsf_CommandCallback_t *Callback;     /**< Command handler of application */
}   crsf_CommandConfig_t;


/** \brief Index of supported direct command */
typedef uint8_t crsf_CommandIndex_t;


/** \brief Count of supported direct commands */
typedef uint8_t crsf_CommandCount_t;

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */


#endif /* APPLAYER_CRSF_APP_COMMANDS_TYPES_H */
