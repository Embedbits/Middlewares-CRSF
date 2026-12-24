/**
 * \defgroup Crsf Crsf
 * \brief Crsf module
 */

/**
 * \author Mr.Nobody
 * \file Crsf_Types.h
 * \ingroup Crsf
 * \brief CRSF (Crossfire) common (C compatible) types definition.
 *
 * Types shared by all modules of CRSF (physical, transport and application
 * layer) - request / function / flag states, device addresses, frame types
 * and description of received frame. Types of the single modules are defined
 * in their own types files (\<Mod\>_Types.h). The file is C compatible, so it
 * can be included also by C modules (eg. HAL layer used by physical layer
 * implementation or application data callbacks).
 */

#ifndef APPLAYER_CRSF_TYPES_H
#define APPLAYER_CRSF_TYPES_H
/* ============================== INCLUDES ================================== */
#include "stdint.h"                         /* Standard types definition      */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/** Null pointer definition */
#define CRSF_NULL_PTR                       ( ( void* ) 0u )

/* ------------------------------ Frame layout ------------------------------ */

/** Maximal length of CRSF frame in bytes - sync byte, length, type, payload and CRC */
#define CRSF_FRAME_MAX_LEN                  ( 64u )

/** Count of bytes in front of the frame length field - sync byte and length */
#define CRSF_FRAME_HEADER_LEN               ( 2u )

/** Count of bytes of frame type field */
#define CRSF_FRAME_TYPE_LEN                 ( 1u )

/** Count of bytes of CRC appended to every frame */
#define CRSF_FRAME_CRC_LEN                  ( 1u )

/** Count of bytes of extended header - destination and origin address */
#define CRSF_FRAME_EXT_HEADER_LEN           ( 2u )

/** Minimal valid value of frame length field (type and CRC) */
#define CRSF_FRAME_LENGTH_MIN               ( CRSF_FRAME_TYPE_LEN + CRSF_FRAME_CRC_LEN )

/** Maximal valid value of frame length field */
#define CRSF_FRAME_LENGTH_MAX               ( CRSF_FRAME_MAX_LEN - CRSF_FRAME_HEADER_LEN )

/** Maximal payload length of broadcast (short header) frame */
#define CRSF_PAYLOAD_MAX_LEN                ( CRSF_FRAME_LENGTH_MAX - CRSF_FRAME_TYPE_LEN - CRSF_FRAME_CRC_LEN )

/** Maximal payload length of extended header frame */
#define CRSF_EXT_PAYLOAD_MAX_LEN            ( CRSF_PAYLOAD_MAX_LEN - CRSF_FRAME_EXT_HEADER_LEN )

/** Sync byte of frames sent to / from flight controller (first byte of frame) */
#define CRSF_SYNC_BYTE_VALUE                ( 0xC8u )

/** Highest frame type with short header (types above use extended header, see \ref Crsf_Get_HeaderType) */
#define CRSF_FRAMETYPE_SHORT_HEADER_LAST    ( 0x27u )

/** First address of dynamic address space (NAT) */
#define CRSF_ADDR_DYNAMIC_FIRST             ( 0x20u )

/** Last address of dynamic address space (NAT) */
#define CRSF_ADDR_DYNAMIC_LAST              ( 0x7Fu )

/* ========================== EXPORTED MACROS =============================== */

/* ============================== TYPEDEFS ================================== */

/** Enumeration used to signal request processing state */
typedef enum
{
    CRSF_REQUEST_ERROR = 0u, /**< Processing request failed  */
    CRSF_REQUEST_OK          /**< Processing request succeed */
}   crsf_RequestState_t;


/** \brief Function status enumeration */
typedef enum
{
    CRSF_FUNCTION_INACTIVE = 0u, /**< Function status is inactive */
    CRSF_FUNCTION_ACTIVE         /**< Function status is active   */
}   crsf_FunctionState_t;


/** \brief Flag states enumeration */
typedef enum
{
    CRSF_FLAG_INACTIVE = 0u, /**< Inactive flag state */
    CRSF_FLAG_ACTIVE         /**< Active flag state   */
}   crsf_FlagState_t;


/**
 * \brief Known device addresses
 *
 * Addresses from the dynamic range (\ref CRSF_ADDR_DYNAMIC_FIRST to
 * \ref CRSF_ADDR_DYNAMIC_LAST) have no enumerator, the value is carried
 * as \ref crsf_DeviceAddr_t explicitly cast from the received byte.
 */
typedef enum
{
    CRSF_ADDR_BROADCAST          = 0x00u, /**< Broadcast address                       */
    CRSF_ADDR_CLOUD              = 0x0Eu, /**< Cloud                                   */
    CRSF_ADDR_USB                = 0x10u, /**< USB device                              */
    CRSF_ADDR_BLUETOOTH          = 0x12u, /**< Bluetooth module / WiFi                 */
    CRSF_ADDR_WIFI_RECEIVER      = 0x13u, /**< Wi-Fi receiver (mobile game/simulator)  */
    CRSF_ADDR_VIDEO_RECEIVER     = 0x14u, /**< Video receiver                          */
    CRSF_ADDR_OSD                = 0x80u, /**< OSD / TBS CORE PNP PRO                  */
    CRSF_ADDR_ESC_1              = 0x90u, /**< ESC 1 (ESC 2 - 8 follow: 0x91 - 0x97)   */
    CRSF_ADDR_ESC_8              = 0x97u, /**< ESC 8                                   */
    CRSF_ADDR_CURRENT_SENSOR     = 0xC0u, /**< Voltage / current sensor                */
    CRSF_ADDR_GPS                = 0xC2u, /**< GPS                                     */
    CRSF_ADDR_BLACKBOX           = 0xC4u, /**< TBS Blackbox                            */
    CRSF_ADDR_FLIGHT_CONTROLLER  = 0xC8u, /**< Flight controller                       */
    CRSF_ADDR_RACE_TAG           = 0xCCu, /**< Race tag                                */
    CRSF_ADDR_VTX                = 0xCEu, /**< VTX                                     */
    CRSF_ADDR_REMOTE_CONTROL     = 0xEAu, /**< Remote control (handset)                */
    CRSF_ADDR_RC_RECEIVER        = 0xECu, /**< R/C receiver / Crossfire Rx             */
    CRSF_ADDR_RC_TRANSMITTER     = 0xEEu  /**< R/C transmitter module / Crossfire Tx   */
}   crsf_DeviceAddr_t;


/**
 * \brief Frame types (see CRSF_FRAMETYPE_xxx in the specification)
 *
 * Types up to \ref CRSF_FRAMETYPE_SHORT_HEADER_LAST are broadcast frames
 * (short header), the others are extended frames (destination and origin
 * address follow the type).
 */
typedef enum
{
    /* Broadcast frames (short header) */
    CRSF_FRAMETYPE_GPS                = 0x02u, /**< GPS                                     */
    CRSF_FRAMETYPE_GPS_TIME           = 0x03u, /**< GPS time                                */
    CRSF_FRAMETYPE_GPS_EXTENDED       = 0x06u, /**< GPS extended                            */
    CRSF_FRAMETYPE_VARIO              = 0x07u, /**< Vario sensor                            */
    CRSF_FRAMETYPE_BATTERY            = 0x08u, /**< Battery sensor                          */
    CRSF_FRAMETYPE_BARO_ALTITUDE      = 0x09u, /**< Barometric altitude and vertical speed  */
    CRSF_FRAMETYPE_HEARTBEAT          = 0x0Bu, /**< Heartbeat                               */
    CRSF_FRAMETYPE_VTX_TELEMETRY      = 0x10u, /**< VTX telemetry                           */
    CRSF_FRAMETYPE_LINK_STATISTICS    = 0x14u, /**< Link statistics                         */
    CRSF_FRAMETYPE_RC_CHANNELS_PACKED = 0x16u, /**< RC channels packed payload              */
    CRSF_FRAMETYPE_SUBSET_RC_CHANNELS = 0x17u, /**< Subset RC channels packed (discouraged) */
    CRSF_FRAMETYPE_LINK_STATISTICS_RX = 0x1Cu, /**< Link statistics RX                      */
    CRSF_FRAMETYPE_LINK_STATISTICS_TX = 0x1Du, /**< Link statistics TX                      */
    CRSF_FRAMETYPE_ATTITUDE           = 0x1Eu, /**< Attitude                                */
    CRSF_FRAMETYPE_MAVLINK_FC         = 0x1Fu, /**< MAVLink FC                              */
    CRSF_FRAMETYPE_FLIGHT_MODE        = 0x21u, /**< Flight mode                             */
    CRSF_FRAMETYPE_ESP_NOW            = 0x22u, /**< ESP_NOW messages                        */

    /* Extended frames (destination and origin address) */
    CRSF_FRAMETYPE_PARAM_PING         = 0x28u, /**< Parameter ping devices                  */
    CRSF_FRAMETYPE_PARAM_DEVICE_INFO  = 0x29u, /**< Parameter device information            */
    CRSF_FRAMETYPE_PARAM_ENTRY        = 0x2Bu, /**< Parameter settings (entry)              */
    CRSF_FRAMETYPE_PARAM_READ         = 0x2Cu, /**< Parameter settings (read)               */
    CRSF_FRAMETYPE_PARAM_WRITE        = 0x2Du, /**< Parameter value (write)                 */
    CRSF_FRAMETYPE_COMMAND            = 0x32u, /**< Direct commands                         */
    CRSF_FRAMETYPE_LOGGING            = 0x34u, /**< Logging (short header)                  */
    CRSF_FRAMETYPE_REMOTE             = 0x3Au, /**< Remote related frames                   */
    CRSF_FRAMETYPE_GAME               = 0x3Cu, /**< Game                                    */
    CRSF_FRAMETYPE_MSP_REQUEST        = 0x7Au, /**< MSP request                             */
    CRSF_FRAMETYPE_MSP_RESPONSE       = 0x7Bu, /**< MSP response                            */
    CRSF_FRAMETYPE_MAVLINK_ENVELOPE   = 0xAAu, /**< MAVLink envelope (short header)         */
    CRSF_FRAMETYPE_MAVLINK_SYS_STATUS = 0xACu  /**< MAVLink system status (short header)    */
}   crsf_FrameType_t;


/** \brief Type used to signal frame / payload length in bytes */
typedef uint8_t crsf_MsgLength_t;


/** \brief First byte of frame (sync byte or device address), raw value */
typedef uint8_t crsf_SyncByte_t;


/** \brief Character of text (names, options, units, free text), text is null-terminated */
typedef char crsf_Text_t;


/** \brief Raw byte of frame or payload buffer */
typedef uint8_t crsf_RawByte_t;


/** \brief Time
 * - Range: 0 - 4 294 967 295 ms
 * - Step size: 1 ms
 * - Offset: 0 ms
 */
typedef uint32_t crsf_Time_t;


/** \brief Type used to signal actual value in counter */
typedef uint32_t crsf_Counter_t;


/** \brief Enumeration used to signal header type of frame */
typedef enum
{
    CRSF_HEADER_SHORT = 0u, /**< Broadcast frame - sync, length, type, payload, CRC  */
    CRSF_HEADER_EXTENDED    /**< Extended frame - destination and origin follow type */
}   crsf_HeaderType_t;


/**
 * \brief Description of received (valid) frame
 *
 * Pointers refer to transport layer buffer and are valid until the next frame
 * is read from the transport layer.
 */
typedef struct
{
    crsf_SyncByte_t       SyncByte;   /**< First byte of the frame (sync byte or address), raw value   */
    crsf_FrameType_t      Type;       /**< Frame type                                                  */
    crsf_HeaderType_t     HeaderType; /**< Short or extended header                                    */
    crsf_DeviceAddr_t     DestAddr;   /**< Destination address (\ref CRSF_ADDR_BROADCAST for short)    */
    crsf_DeviceAddr_t     OrigAddr;   /**< Origin address (\ref CRSF_ADDR_BROADCAST for short)         */
    crsf_RawByte_t       *Payload;    /**< Payload (behind extended header)                            */
    crsf_MsgLength_t      PayloadLen; /**< Payload length in bytes                                     */
    crsf_RawByte_t       *Raw;        /**< Complete frame (sync byte ... CRC), eg. for routing         */
    crsf_MsgLength_t      RawLen;     /**< Complete frame length in bytes                              */
}   crsf_Frame_t;

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */

/**
 * \brief Checks if frame of given type has extended header
 *
 * Frames with type 0x28 and higher have extended header (destination and
 * origin address), except of explicitly mentioned short header frames
 * (Logging, MAVLink envelope, MAVLink system status).
 *
 * \param frameType [in]: Frame type
 *
 * \return Header type of the frame
 */
static inline crsf_HeaderType_t Crsf_Get_HeaderType( crsf_FrameType_t frameType )
{
    crsf_HeaderType_t headerType = CRSF_HEADER_SHORT;

    if( ( CRSF_FRAMETYPE_SHORT_HEADER_LAST  <  frameType ) &&
        ( CRSF_FRAMETYPE_LOGGING            != frameType ) &&
        ( CRSF_FRAMETYPE_MAVLINK_ENVELOPE   != frameType ) &&
        ( CRSF_FRAMETYPE_MAVLINK_SYS_STATUS != frameType )    )
    {
        headerType = CRSF_HEADER_EXTENDED;
    }
    else
    {
        /* Broadcast frame or short header frame of extended range */
    }

    return ( headerType );
}


#endif /* APPLAYER_CRSF_TYPES_H */
