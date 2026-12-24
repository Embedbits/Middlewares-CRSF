/**
 * \defgroup Crsf_App_Telemetry Crsf_App_Telemetry
 * \ingroup Crsf
 * \brief CRSF telemetry module - reception (callbacks) and transmission of frames
 */

/**
 * \author Mr.Nobody
 * \file Crsf_App_Telemetry_Types.h
 * \ingroup Crsf_App_Telemetry
 * \brief CRSF telemetry module global types definition
 *
 * This file contains the types definitions used across the module and are
 * available for other modules through Port file.
 *
 */

#ifndef APPLAYER_CRSF_APP_TELEMETRY_TYPES_H
#define APPLAYER_CRSF_APP_TELEMETRY_TYPES_H
/* ============================== INCLUDES ================================== */
#include "Crsf_Types.h"                     /* Common types of CRSF modules   */
#include "Crsf_App_Codec_Types.h"           /* Payloads of telemetry frames   */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/* ========================== EXPORTED MACROS =============================== */

/* ============================== TYPEDEFS ================================== */

/** \brief Callback of received 0x02 GPS frame */
typedef void ( crsf_GpsCallback_t )              ( crsf_Gps_t * const data );

/** \brief Callback of received 0x03 GPS time frame */
typedef void ( crsf_GpsTimeCallback_t )          ( crsf_GpsTime_t * const data );

/** \brief Callback of received 0x06 GPS extended frame */
typedef void ( crsf_GpsExtendedCallback_t )      ( crsf_GpsExtended_t * const data );

/** \brief Callback of received 0x07 Vario frame */
typedef void ( crsf_VarioCallback_t )            ( crsf_Vario_t * const data );

/** \brief Callback of received 0x08 Battery frame */
typedef void ( crsf_BatteryCallback_t )          ( crsf_Battery_t * const data );

/** \brief Callback of received 0x09 Barometric altitude frame */
typedef void ( crsf_BaroAltitudeCallback_t )     ( crsf_BaroAltitude_t * const data );

/** \brief Callback of received 0x0B Heartbeat frame */
typedef void ( crsf_HeartbeatCallback_t )        ( crsf_Heartbeat_t * const data );

/** \brief Callback of received 0x10 VTX telemetry frame */
typedef void ( crsf_VtxTelemetryCallback_t )     ( crsf_VtxTelemetry_t * const data );

/** \brief Callback of received 0x14 Link statistics frame */
typedef void ( crsf_LinkStatisticsCallback_t )   ( crsf_LinkStatistics_t * const data );

/** \brief Callback of received 0x1C Link statistics RX frame */
typedef void ( crsf_LinkStatisticsRxCallback_t ) ( crsf_LinkStatisticsRx_t * const data );

/** \brief Callback of received 0x1D Link statistics TX frame */
typedef void ( crsf_LinkStatisticsTxCallback_t ) ( crsf_LinkStatisticsTx_t * const data );

/** \brief Callback of received 0x1E Attitude frame */
typedef void ( crsf_AttitudeCallback_t )         ( crsf_Attitude_t * const data );

/** \brief Callback of received 0x1F MAVLink FC frame */
typedef void ( crsf_MavLinkFcCallback_t )        ( crsf_MavLinkFc_t * const data );

/** \brief Callback of received 0x21 Flight mode frame */
typedef void ( crsf_FlightModeCallback_t )       ( crsf_FlightMode_t * const data );

/** \brief Callback of received 0x22 ESP_NOW frame */
typedef void ( crsf_EspNowCallback_t )           ( crsf_EspNow_t * const data );

/** \brief Callback of received 0x3A.0x10 Timing correction frame */
typedef void ( crsf_TimingCorrectionCallback_t ) ( crsf_TimingCorrection_t * const data );

/** \brief Callback of received 0xAC MAVLink system status frame */
typedef void ( crsf_MavLinkSysStatusCallback_t ) ( crsf_MavLinkSysStatus_t * const data );


/**
 * \brief Callbacks of received telemetry frames (\ref Crsf::AppLayer::TelemetryRx)
 *
 * Frame type with null callback is not processed. Callback is called only for
 * frame with valid payload length.
 */
typedef struct
{
    crsf_GpsCallback_t              *Gps;              /**< 0x02 GPS                     */
    crsf_GpsTimeCallback_t          *GpsTime;          /**< 0x03 GPS time                */
    crsf_GpsExtendedCallback_t      *GpsExtended;      /**< 0x06 GPS extended            */
    crsf_VarioCallback_t            *Vario;            /**< 0x07 Vario                   */
    crsf_BatteryCallback_t          *Battery;          /**< 0x08 Battery                 */
    crsf_BaroAltitudeCallback_t     *BaroAltitude;     /**< 0x09 Barometric altitude     */
    crsf_HeartbeatCallback_t        *Heartbeat;        /**< 0x0B Heartbeat               */
    crsf_VtxTelemetryCallback_t     *VtxTelemetry;     /**< 0x10 VTX telemetry           */
    crsf_LinkStatisticsCallback_t   *LinkStatistics;   /**< 0x14 Link statistics         */
    crsf_LinkStatisticsRxCallback_t *LinkStatisticsRx; /**< 0x1C Link statistics RX      */
    crsf_LinkStatisticsTxCallback_t *LinkStatisticsTx; /**< 0x1D Link statistics TX      */
    crsf_AttitudeCallback_t         *Attitude;         /**< 0x1E Attitude                */
    crsf_MavLinkFcCallback_t        *MavLinkFc;        /**< 0x1F MAVLink FC              */
    crsf_FlightModeCallback_t       *FlightMode;       /**< 0x21 Flight mode             */
    crsf_EspNowCallback_t           *EspNow;           /**< 0x22 ESP_NOW                 */
    crsf_TimingCorrectionCallback_t *TimingCorrection; /**< 0x3A.0x10 Timing correction  */
    crsf_MavLinkSysStatusCallback_t *MavLinkSysStatus; /**< 0xAC MAVLink system status   */
}   crsf_TelemetryCallbacks_t;

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */


#endif /* APPLAYER_CRSF_APP_TELEMETRY_TYPES_H */
