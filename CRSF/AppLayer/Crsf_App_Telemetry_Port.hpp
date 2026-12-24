/**
 * \author Mr.Nobody
 * \file Crsf_App_Telemetry_Port.hpp
 * \ingroup Crsf_App_Telemetry
 * \brief CRSF telemetry module public functionality - reception (callbacks) and transmission of frames.
 */

#ifndef APPLAYER_CRSF_APP_TELEMETRY_PORT_HPP
#define APPLAYER_CRSF_APP_TELEMETRY_PORT_HPP

/* ============================= INCLUDES =================================== */
#include "Crsf_App_Telemetry_Types.h"       /* Module types definition        */
#include "Crsf_App_Commands_Types.h"        /* Direct command IDs             */
#include "Crsf_App_Port.hpp"                /* Frame handler / sender         */
/* ============================= TYPEDEFS =================================== */

/* ========================= SYMBOLIC CONSTANTS ============================= */

/* ========================= EXPORTED MACROS ================================ */

/* ========================= EXPORTED VARIABLES ============================= */

/* ======================== EXPORTED FUNCTIONS ============================== */

namespace Crsf
{
namespace AppLayer
{
    /**
     * \brief Receiver of telemetry frames
     *
     * Decodes received frames and passes them to application callbacks
     * (\ref crsf_TelemetryCallbacks_t). Frame type without callback is not
     * processed. Frames with too short payload are ignored and counted.
     */
    class TelemetryRx : public FrameHandler
    {
    public:
        explicit TelemetryRx( crsf_TelemetryCallbacks_t &callbacks );

        crsf_FrameTypeStatus_t Get_FrameTypeStatus( crsf_FrameType_t frameType ) const override;
        void                   Process_Frame( crsf_Frame_t &frame, FrameSender &sender ) override;

        crsf_Counter_t Get_InvalidPayloadCnt( void ) const;

    private:

        /** Application callbacks */
        const crsf_TelemetryCallbacks_t &telemetryCallbacks;

        /** Count of frames with invalid payload */
        crsf_Counter_t invalidPayloadCnt = 0u;
    };


    /**
     * \brief Transmitter of telemetry and other frames
     *
     * Encodes data structures and sends them by frame sender (application
     * core). Every function returns \ref CRSF_REQUEST_ERROR if the frame could
     * not be queued (transmit queue full).
     */
    class TelemetryTx
    {
    public:
        explicit TelemetryTx( FrameSender &frameSender );

        crsf_RequestState_t Send_Gps             ( crsf_Gps_t &data );
        crsf_RequestState_t Send_GpsTime         ( crsf_GpsTime_t &data );
        crsf_RequestState_t Send_GpsExtended     ( crsf_GpsExtended_t &data );
        crsf_RequestState_t Send_Vario           ( crsf_Vario_t &data );
        crsf_RequestState_t Send_Battery         ( crsf_Battery_t &data );
        crsf_RequestState_t Send_BaroAltitude    ( crsf_BaroAltitude_t &data );
        crsf_RequestState_t Send_Heartbeat       ( void );
        crsf_RequestState_t Send_VtxTelemetry    ( crsf_VtxTelemetry_t &data );
        crsf_RequestState_t Send_LinkStatistics  ( crsf_LinkStatistics_t &data );
        crsf_RequestState_t Send_RcChannels      ( crsf_RcChannels_t &data );
        crsf_RequestState_t Send_LinkStatisticsRx( crsf_LinkStatisticsRx_t &data );
        crsf_RequestState_t Send_LinkStatisticsTx( crsf_LinkStatisticsTx_t &data );
        crsf_RequestState_t Send_Attitude        ( crsf_Attitude_t &data );
        crsf_RequestState_t Send_MavLinkFc       ( crsf_MavLinkFc_t &data );
        crsf_RequestState_t Send_FlightMode      ( const crsf_Text_t * const name );
        crsf_RequestState_t Send_EspNow          ( crsf_EspNow_t &data );
        crsf_RequestState_t Send_TimingCorrection( crsf_DeviceAddr_t destAddr, crsf_TimingCorrection_t &data );
        crsf_RequestState_t Send_MavLinkSysStatus( crsf_MavLinkSysStatus_t &data );
        crsf_RequestState_t Send_ParamPing       ( crsf_DeviceAddr_t destAddr );
        crsf_RequestState_t Send_Command         ( crsf_DeviceAddr_t destAddr,
                                                   crsf_CmdId_t commandId,
                                                   crsf_SubCmdId_t subCommandId,
                                                   crsf_RawByte_t * const data,
                                                   crsf_MsgLength_t dataLen );

    private:

        /** Frame sender (application core) */
        FrameSender &sender;

        /** Payload buffer */
        crsf_RawByte_t payload[ CRSF_PAYLOAD_MAX_LEN ] = { 0u };
    };
} /* namespace AppLayer */
} /* namespace Crsf */

#endif /* APPLAYER_CRSF_APP_TELEMETRY_PORT_HPP */
