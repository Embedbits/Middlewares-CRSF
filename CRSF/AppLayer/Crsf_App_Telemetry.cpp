/**
 * \author Mr.Nobody
 * \file Crsf_App_Telemetry.cpp
 * \ingroup Crsf_App_Telemetry
 * \brief CRSF telemetry - reception (callbacks) and transmission of frames.
 */

/* ============================= INCLUDES =================================== */
#include "Crsf_App_Telemetry.hpp"           /* Self include                   */
#include "Crsf_App_Telemetry_Port.hpp"      /* Own port file include          */
#include "Crsf_App_Telemetry_Types.h"       /* Module types definitions       */
#include "Crsf_App_Codec_Port.hpp"          /* Payload encoding / decoding    */
#include "Crsf_Crc_Port.hpp"                /* Command CRC                    */
/* ============================= TYPEDEFS =================================== */

/* ======================= FORWARD DECLARATIONS ============================= */

template< typename CALLBACK >
static crsf_FlagState_t Get_AssignedStatus( CALLBACK callback );

template< typename DataType >
static void crsf_DecodeAndNotify( crsf_RequestState_t ( *decoder )( crsf_RawByte_t * const,
                                                                      crsf_MsgLength_t,
                                                                      DataType & ),
                                  void ( *callback )( DataType * const ),
                                  crsf_Frame_t &frame,
                                  crsf_Counter_t &invalidPayloadCnt );

/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Length of command header (command ID and sub-command ID) */
static constexpr crsf_MsgLength_t crsf_CommandHeaderLen = 2u;

/** Length of command CRC */
static constexpr crsf_MsgLength_t crsf_CommandCrcLen = 1u;

/* ============================== MACROS ==================================== */

/* ========================= EXPORTED VARIABLES ============================= */

/* ========================== LOCAL VARIABLES =============================== */

/* ======================== EXPORTED FUNCTIONS ============================== */

/* ------------------------------ TelemetryRx ------------------------------- */

/**
 * \brief Constructor of telemetry receiver
 *
 * \param callbacks [in]: Application callbacks (object shall exist during
 *                        the whole life of receiver)
 */
Crsf::AppLayer::TelemetryRx::TelemetryRx( crsf_TelemetryCallbacks_t &callbacks ) :
    telemetryCallbacks( callbacks )
{
}


/** \brief Frame type is supported if application callback is assigned */
crsf_FrameTypeStatus_t Crsf::AppLayer::TelemetryRx::Get_FrameTypeStatus( crsf_FrameType_t frameType ) const
{
    crsf_FlagState_t supported = CRSF_FLAG_INACTIVE;

    if( CRSF_FRAMETYPE_GPS == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.Gps );
    }
    else if( CRSF_FRAMETYPE_GPS_TIME == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.GpsTime );
    }
    else if( CRSF_FRAMETYPE_GPS_EXTENDED == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.GpsExtended );
    }
    else if( CRSF_FRAMETYPE_VARIO == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.Vario );
    }
    else if( CRSF_FRAMETYPE_BATTERY == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.Battery );
    }
    else if( CRSF_FRAMETYPE_BARO_ALTITUDE == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.BaroAltitude );
    }
    else if( CRSF_FRAMETYPE_HEARTBEAT == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.Heartbeat );
    }
    else if( CRSF_FRAMETYPE_VTX_TELEMETRY == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.VtxTelemetry );
    }
    else if( CRSF_FRAMETYPE_LINK_STATISTICS == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.LinkStatistics );
    }
    else if( CRSF_FRAMETYPE_LINK_STATISTICS_RX == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.LinkStatisticsRx );
    }
    else if( CRSF_FRAMETYPE_LINK_STATISTICS_TX == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.LinkStatisticsTx );
    }
    else if( CRSF_FRAMETYPE_ATTITUDE == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.Attitude );
    }
    else if( CRSF_FRAMETYPE_MAVLINK_FC == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.MavLinkFc );
    }
    else if( CRSF_FRAMETYPE_FLIGHT_MODE == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.FlightMode );
    }
    else if( CRSF_FRAMETYPE_ESP_NOW == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.EspNow );
    }
    else if( CRSF_FRAMETYPE_REMOTE == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.TimingCorrection );
    }
    else if( CRSF_FRAMETYPE_MAVLINK_SYS_STATUS == frameType )
    {
        supported = Get_AssignedStatus( telemetryCallbacks.MavLinkSysStatus );
    }
    else
    {
        supported = CRSF_FLAG_INACTIVE;
    }

    crsf_FrameTypeStatus_t status = CRSF_FRAMETYPE_NOT_SUPPORTED;

    if( CRSF_FLAG_ACTIVE == supported )
    {
        status = CRSF_FRAMETYPE_SUPPORTED;
    }
    else
    {
        status = CRSF_FRAMETYPE_NOT_SUPPORTED;
    }

    return ( status );
}


/**
 * \brief Decodes received frame and calls application callback
 *
 * \param frame  [in]: Received frame
 * \param sender [in]: Not used
 */
void Crsf::AppLayer::TelemetryRx::Process_Frame( crsf_Frame_t &frame, FrameSender &sender )
{
    (void)sender;

    const crsf_TelemetryCallbacks_t &cb = telemetryCallbacks;

    if( CRSF_FRAMETYPE_GPS == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_Gps, cb.Gps, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_GPS_TIME == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_GpsTime, cb.GpsTime, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_GPS_EXTENDED == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_GpsExtended, cb.GpsExtended, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_VARIO == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_Vario, cb.Vario, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_BATTERY == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_Battery, cb.Battery, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_BARO_ALTITUDE == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_BaroAltitude, cb.BaroAltitude, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_HEARTBEAT == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_Heartbeat, cb.Heartbeat, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_VTX_TELEMETRY == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_VtxTelemetry, cb.VtxTelemetry, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_LINK_STATISTICS_RX == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_LinkStatisticsRx, cb.LinkStatisticsRx, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_LINK_STATISTICS_TX == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_LinkStatisticsTx, cb.LinkStatisticsTx, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_ATTITUDE == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_Attitude, cb.Attitude, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_MAVLINK_FC == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_MavLinkFc, cb.MavLinkFc, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_FLIGHT_MODE == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_FlightMode, cb.FlightMode, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_ESP_NOW == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_EspNow, cb.EspNow, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_MAVLINK_SYS_STATUS == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_MavLinkSysStatus, cb.MavLinkSysStatus, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_LINK_STATISTICS == frame.Type )
    {
        crsf_DecodeAndNotify( Codec::Decode_LinkStatistics, cb.LinkStatistics, frame, invalidPayloadCnt );
    }
    else if( CRSF_FRAMETYPE_REMOTE == frame.Type )
    {
        if( ( 0u                                    <  frame.PayloadLen    ) &&
            ( CRSF_REMOTE_SUBTYPE_TIMING_CORRECTION == frame.Payload[ 0u ] )    )
        {
            crsf_DecodeAndNotify( Codec::Decode_TimingCorrection, cb.TimingCorrection, frame, invalidPayloadCnt );
        }
        else
        {
            /* Other sub-types of remote related frames are not processed */
        }
    }
    else
    {
        /* Frame type not processed by the handler */
    }
}


/** \brief Returns count of frames with invalid (too short) payload */
crsf_Counter_t Crsf::AppLayer::TelemetryRx::Get_InvalidPayloadCnt( void ) const
{
    return ( invalidPayloadCnt );
}

/* ------------------------------ TelemetryTx ------------------------------- */

/**
 * \brief Constructor of telemetry transmitter
 *
 * \param frameSender [in]: Frame sender (application core)
 */
Crsf::AppLayer::TelemetryTx::TelemetryTx( FrameSender &frameSender ) :
    sender( frameSender )
{
}


/** \brief Sends 0x02 GPS */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_Gps( crsf_Gps_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_Gps( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_GPS, payload, payloadLen ) );
}


/** \brief Sends 0x03 GPS time */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_GpsTime( crsf_GpsTime_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_GpsTime( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_GPS_TIME, payload, payloadLen ) );
}


/** \brief Sends 0x06 GPS extended */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_GpsExtended( crsf_GpsExtended_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_GpsExtended( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_GPS_EXTENDED, payload, payloadLen ) );
}


/** \brief Sends 0x07 Vario */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_Vario( crsf_Vario_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_Vario( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_VARIO, payload, payloadLen ) );
}


/** \brief Sends 0x08 Battery */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_Battery( crsf_Battery_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_Battery( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_BATTERY, payload, payloadLen ) );
}


/** \brief Sends 0x09 Barometric altitude */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_BaroAltitude( crsf_BaroAltitude_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_BaroAltitude( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_BARO_ALTITUDE, payload, payloadLen ) );
}


/** \brief Sends 0x0B Heartbeat with own device address */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_Heartbeat( void )
{
    crsf_Heartbeat_t       data       = { static_cast<crsf_HeartbeatOrigin_t>( sender.Get_DeviceAddr() ) };
    const crsf_MsgLength_t payloadLen = Codec::Encode_Heartbeat( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_HEARTBEAT, payload, payloadLen ) );
}


/** \brief Sends 0x10 VTX telemetry */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_VtxTelemetry( crsf_VtxTelemetry_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_VtxTelemetry( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_VTX_TELEMETRY, payload, payloadLen ) );
}


/** \brief Sends 0x14 Link statistics */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_LinkStatistics( crsf_LinkStatistics_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_LinkStatistics( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_LINK_STATISTICS, payload, payloadLen ) );
}


/** \brief Sends 0x16 RC channels packed */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_RcChannels( crsf_RcChannels_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_RcChannels( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_RC_CHANNELS_PACKED, payload, payloadLen ) );
}


/** \brief Sends 0x1C Link statistics RX */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_LinkStatisticsRx( crsf_LinkStatisticsRx_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_LinkStatisticsRx( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_LINK_STATISTICS_RX, payload, payloadLen ) );
}


/** \brief Sends 0x1D Link statistics TX */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_LinkStatisticsTx( crsf_LinkStatisticsTx_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_LinkStatisticsTx( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_LINK_STATISTICS_TX, payload, payloadLen ) );
}


/** \brief Sends 0x1E Attitude */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_Attitude( crsf_Attitude_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_Attitude( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_ATTITUDE, payload, payloadLen ) );
}


/** \brief Sends 0x1F MAVLink FC */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_MavLinkFc( crsf_MavLinkFc_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_MavLinkFc( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_MAVLINK_FC, payload, payloadLen ) );
}


/** \brief Sends 0x21 Flight mode (name is truncated to CRSF_STRING_MAX_LEN - 1 characters) */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_FlightMode( const crsf_Text_t * const name )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_FlightMode( name, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_FLIGHT_MODE, payload, payloadLen ) );
}


/** \brief Sends 0x22 ESP_NOW */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_EspNow( crsf_EspNow_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_EspNow( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_ESP_NOW, payload, payloadLen ) );
}


/**
 * \brief Sends 0x3A.0x10 Timing correction (extended frame)
 *
 * \param destAddr [in]: Destination address (usually remote control)
 * \param data     [in]: Timing correction
 */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_TimingCorrection( crsf_DeviceAddr_t destAddr,
                                                                        crsf_TimingCorrection_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_TimingCorrection( data, payload );

    return ( sender.Send_ExtFrame( CRSF_FRAMETYPE_REMOTE, destAddr, payload, payloadLen ) );
}


/** \brief Sends 0xAC MAVLink system status */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_MavLinkSysStatus( crsf_MavLinkSysStatus_t &data )
{
    const crsf_MsgLength_t payloadLen = Codec::Encode_MavLinkSysStatus( data, payload );

    return ( sender.Send_Frame( CRSF_FRAMETYPE_MAVLINK_SYS_STATUS, payload, payloadLen ) );
}


/**
 * \brief Sends 0x28 Parameter ping devices
 *
 * \param destAddr [in]: Pinged device or \ref CRSF_ADDR_BROADCAST for all devices
 */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_ParamPing( crsf_DeviceAddr_t destAddr )
{
    return ( sender.Send_ExtFrame( CRSF_FRAMETYPE_PARAM_PING, destAddr, nullptr, 0u ) );
}


/**
 * \brief Sends 0x32 Direct command (command CRC is appended)
 *
 * \param destAddr     [in]: Destination address
 * \param commandId    [in]: Command ID (CRSF_CMDID_xxx)
 * \param subCommandId [in]: Sub-command ID (CRSF_SUBCMD_xxx)
 * \param data         [in]: Command data (can be null if dataLen is 0)
 * \param dataLen      [in]: Command data length (maximally CRSF_EXT_PAYLOAD_MAX_LEN - 3)
 *
 * \return \ref CRSF_REQUEST_ERROR if data are too long or the frame could not be queued
 */
crsf_RequestState_t Crsf::AppLayer::TelemetryTx::Send_Command( crsf_DeviceAddr_t destAddr,
                                                               crsf_CmdId_t commandId,
                                                               crsf_SubCmdId_t subCommandId,
                                                               crsf_RawByte_t * const data,
                                                               crsf_MsgLength_t dataLen )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( CRSF_EXT_PAYLOAD_MAX_LEN - crsf_CommandHeaderLen - crsf_CommandCrcLen ) >= dataLen )
    {
        crsf_RawByte_t       header[] = { static_cast<crsf_RawByte_t>( CRSF_FRAMETYPE_COMMAND ),
                                          static_cast<crsf_RawByte_t>( destAddr ),
                                          static_cast<crsf_RawByte_t>( sender.Get_DeviceAddr() ) };

        PayloadWriter writer( payload, CRSF_EXT_PAYLOAD_MAX_LEN );

        writer.Put_U8   ( commandId );
        writer.Put_U8   ( subCommandId );
        writer.Put_Bytes( data, dataLen );

        crsf_Crc8_t commandCrc = Crc8::commandCrc.Get_Crc( header, sizeof( header ) );
        commandCrc             = Crc8::commandCrc.Update_Crc( commandCrc, payload, writer.Get_Length() );

        writer.Put_U8( commandCrc );

        retState = sender.Send_ExtFrame( CRSF_FRAMETYPE_COMMAND, destAddr, payload, writer.Get_Length() );
    }
    else
    {
        /* Data too long */
    }

    return ( retState );
}

/* ========================== LOCAL FUNCTIONS =============================== */

/**
 * \brief Returns \ref CRSF_FLAG_ACTIVE if callback is assigned
 *
 * \param callback [in]: Application callback
 *
 * \return \ref CRSF_FLAG_ACTIVE for assigned callback, \ref CRSF_FLAG_INACTIVE for null
 */
template< typename CALLBACK >
static crsf_FlagState_t Get_AssignedStatus( CALLBACK callback )
{
    crsf_FlagState_t assigned = CRSF_FLAG_INACTIVE;

    if( nullptr != callback )
    {
        assigned = CRSF_FLAG_ACTIVE;
    }
    else
    {
        assigned = CRSF_FLAG_INACTIVE;
    }

    return ( assigned );
}


/**
 * \brief Decodes a frame and notifies the callback if successful
 *
 * \param decoder           [in]: Payload decoder
 * \param callback          [in]: Application callback
 * \param frame             [in]: Received frame
 * \param invalidPayloadCnt [in/out]: Counter of invalid payloads
 */
template< typename DataType >
static void crsf_DecodeAndNotify( crsf_RequestState_t ( *decoder )( crsf_RawByte_t * const,
                                                                      crsf_MsgLength_t,
                                                                      DataType & ),
                                  void ( *callback )( DataType * const ),
                                  crsf_Frame_t &frame,
                                  crsf_Counter_t &invalidPayloadCnt )
{
    DataType data = {};

    if( nullptr != callback )
    {
        const crsf_RequestState_t retState = decoder( frame.Payload, frame.PayloadLen, data );

        if( CRSF_REQUEST_OK == retState )
        {
            callback( &data );
        }
        else
        {
            invalidPayloadCnt++;
        }
    }
    else
    {
        invalidPayloadCnt++;
    }
}

/* =============================== TASKS ==================================== */
