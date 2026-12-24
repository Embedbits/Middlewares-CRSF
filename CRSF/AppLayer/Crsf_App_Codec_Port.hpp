/**
 * \author Mr.Nobody
 * \file Crsf_App_Codec_Port.hpp
 * \ingroup Crsf_App_Codec
 * \brief CRSF payload encoding and decoding module public functionality.
 *
 * - \ref Crsf::PayloadWriter / \ref Crsf::PayloadReader - bounds checked
 *   big endian access to payload buffer.
 * - \ref Crsf::Codec - encoding (structure -> payload) and decoding
 *   (payload -> structure) of broadcast frames and helper conversions.
 *
 * Encoders write into payload buffer of at least \ref CRSF_PAYLOAD_MAX_LEN
 * bytes and return payload length. Decoders accept payload longer than
 * expected (extra fields of newer protocol versions are ignored) and fail if
 * payload is shorter than expected.
 */

#ifndef APPLAYER_CRSF_APP_CODEC_PORT_HPP
#define APPLAYER_CRSF_APP_CODEC_PORT_HPP

/* ============================= INCLUDES =================================== */
#include "Crsf_App_Codec_Types.h"           /* Module types definition        */
/* ============================= TYPEDEFS =================================== */

/* ========================= SYMBOLIC CONSTANTS ============================= */

/* ========================= EXPORTED MACROS ================================ */

/* ========================= EXPORTED VARIABLES ============================= */

/* ======================== EXPORTED FUNCTIONS ============================== */

namespace Crsf
{
    /**
     * \brief Big endian writer into payload buffer
     *
     * Writing behind the end of buffer is ignored and signaled by
     * \ref Get_OverflowState.
     */
    class PayloadWriter
    {
    public:
        PayloadWriter( crsf_RawByte_t * const buffer, crsf_MsgLength_t bufferSize );

        void Put_U8    ( crsf_RawByte_t value );
        void Put_U16   ( crsf_RawWord16_t value );
        void Put_U24   ( crsf_RawWord32_t value );
        void Put_U32   ( crsf_RawWord32_t value );
        void Put_Bytes ( crsf_RawByte_t * const data, crsf_MsgLength_t length );
        void Put_String( const crsf_Text_t * const text );

        crsf_MsgLength_t Get_Length       ( void ) const;
        crsf_FlagState_t Get_OverflowState( void ) const;

    private:
        crsf_RawByte_t * const   buff;
        const crsf_MsgLength_t   size;
        crsf_MsgLength_t         position = 0u;
        crsf_FlagState_t         overflow = CRSF_FLAG_INACTIVE;
    };


    /**
     * \brief Big endian reader of payload buffer
     *
     * Reading behind the end of payload returns 0 and it is signaled by
     * \ref Get_UnderflowState.
     */
    class PayloadReader
    {
    public:
        PayloadReader( crsf_RawByte_t * const buffer, crsf_MsgLength_t bufferLength );

        crsf_RawByte_t   Get_U8 ( void );
        crsf_RawWord16_t Get_U16( void );
        crsf_RawWord32_t Get_U24( void );
        crsf_RawWord32_t Get_U32( void );
        void             Get_Bytes ( crsf_RawByte_t * const data, crsf_MsgLength_t count );
        void             Get_String( crsf_Text_t * const text, crsf_MsgLength_t textSize );

        crsf_MsgLength_t Get_Remaining( void ) const;
        const crsf_RawByte_t *Get_Position( void ) const;
        crsf_FlagState_t Get_UnderflowState( void ) const;

    private:
        const crsf_RawByte_t * const buff;
        const crsf_MsgLength_t       length;
        crsf_MsgLength_t             position  = 0u;
        crsf_FlagState_t             underflow = CRSF_FLAG_INACTIVE;
    };


namespace Codec
{
    /* ------------------------- Payload lengths ---------------------------- */

    static constexpr crsf_MsgLength_t gpsLen               = 15u; /**< 0x02 payload length */
    static constexpr crsf_MsgLength_t gpsTimeLen           = 9u;  /**< 0x03 payload length */
    static constexpr crsf_MsgLength_t gpsExtendedLen       = 20u; /**< 0x06 payload length */
    static constexpr crsf_MsgLength_t varioLen             = 2u;  /**< 0x07 payload length */
    static constexpr crsf_MsgLength_t batteryLen           = 8u;  /**< 0x08 payload length */
    static constexpr crsf_MsgLength_t baroAltitudeLen      = 3u;  /**< 0x09 payload length */
    static constexpr crsf_MsgLength_t heartbeatLen         = 2u;  /**< 0x0B payload length */
    static constexpr crsf_MsgLength_t vtxTelemetryLen      = 5u;  /**< 0x10 payload length */
    static constexpr crsf_MsgLength_t linkStatisticsLen    = 10u; /**< 0x14 payload length */
    static constexpr crsf_MsgLength_t rcChannelsLen        = 22u; /**< 0x16 payload length */
    static constexpr crsf_MsgLength_t linkStatisticsRxLen  = 5u;  /**< 0x1C payload length */
    static constexpr crsf_MsgLength_t linkStatisticsTxLen  = 6u;  /**< 0x1D payload length */
    static constexpr crsf_MsgLength_t attitudeLen          = 6u;  /**< 0x1E payload length */
    static constexpr crsf_MsgLength_t mavLinkFcLen         = 9u;  /**< 0x1F payload length */
    static constexpr crsf_MsgLength_t espNowLen            = 52u; /**< 0x22 payload length */
    static constexpr crsf_MsgLength_t timingCorrectionLen  = 9u;  /**< 0x3A.0x10 payload length (incl. sub-type) */
    static constexpr crsf_MsgLength_t mavLinkSysStatusLen  = 12u; /**< 0xAC payload length */

    /* ---------------------------- Encoders -------------------------------- */

    crsf_MsgLength_t Encode_Gps             ( crsf_Gps_t &data,              crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_GpsTime         ( crsf_GpsTime_t &data,          crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_GpsExtended     ( crsf_GpsExtended_t &data,      crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_Vario           ( crsf_Vario_t &data,            crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_Battery         ( crsf_Battery_t &data,          crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_BaroAltitude    ( crsf_BaroAltitude_t &data,     crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_Heartbeat       ( crsf_Heartbeat_t &data,        crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_VtxTelemetry    ( crsf_VtxTelemetry_t &data,     crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_LinkStatistics  ( crsf_LinkStatistics_t &data,   crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_RcChannels      ( crsf_RcChannels_t &data,       crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_LinkStatisticsRx( crsf_LinkStatisticsRx_t &data, crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_LinkStatisticsTx( crsf_LinkStatisticsTx_t &data, crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_Attitude        ( crsf_Attitude_t &data,         crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_MavLinkFc       ( crsf_MavLinkFc_t &data,        crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_FlightMode      ( const crsf_Text_t * const name,      crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_EspNow          ( crsf_EspNow_t &data,           crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_TimingCorrection( crsf_TimingCorrection_t &data, crsf_RawByte_t * const payload );
    crsf_MsgLength_t Encode_MavLinkSysStatus( crsf_MavLinkSysStatus_t &data, crsf_RawByte_t * const payload );

    /* ---------------------------- Decoders -------------------------------- */

    crsf_RequestState_t Decode_Gps             ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_Gps_t &data );
    crsf_RequestState_t Decode_GpsTime         ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_GpsTime_t &data );
    crsf_RequestState_t Decode_GpsExtended     ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_GpsExtended_t &data );
    crsf_RequestState_t Decode_Vario           ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_Vario_t &data );
    crsf_RequestState_t Decode_Battery         ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_Battery_t &data );
    crsf_RequestState_t Decode_BaroAltitude    ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_BaroAltitude_t &data );
    crsf_RequestState_t Decode_Heartbeat       ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_Heartbeat_t &data );
    crsf_RequestState_t Decode_VtxTelemetry    ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_VtxTelemetry_t &data );
    crsf_RequestState_t Decode_LinkStatistics  ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_LinkStatistics_t &data );
    crsf_RequestState_t Decode_RcChannels      ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_RcChannels_t &data );
    crsf_RequestState_t Decode_LinkStatisticsRx( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_LinkStatisticsRx_t &data );
    crsf_RequestState_t Decode_LinkStatisticsTx( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_LinkStatisticsTx_t &data );
    crsf_RequestState_t Decode_Attitude        ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_Attitude_t &data );
    crsf_RequestState_t Decode_MavLinkFc       ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_MavLinkFc_t &data );
    crsf_RequestState_t Decode_FlightMode      ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_FlightMode_t &data );
    crsf_RequestState_t Decode_EspNow          ( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_EspNow_t &data );
    crsf_RequestState_t Decode_TimingCorrection( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_TimingCorrection_t &data );
    crsf_RequestState_t Decode_MavLinkSysStatus( crsf_RawByte_t * const payload, crsf_MsgLength_t payloadLen, crsf_MavLinkSysStatus_t &data );

    /* ---------------------------- Conversions ----------------------------- */

    crsf_PulseUs_t             Get_ChannelUs          ( crsf_RcChannelValue_t channelValue );
    crsf_RcChannelValue_t      Get_ChannelValue       ( crsf_PulseUs_t pulseUs );

    crsf_AltitudePacked_t      Get_AltitudePacked     ( crsf_AltitudeDm_t altitudeDm );
    crsf_AltitudeDm_t          Get_AltitudeDm         ( crsf_AltitudePacked_t altitudePacked );
    crsf_VerticalSpeedPacked_t Get_VerticalSpeedPacked( crsf_Speed_t verticalSpeedCmS );
    crsf_Speed_t               Get_VerticalSpeedCmS   ( crsf_VerticalSpeedPacked_t verticalSpeedPacked );

} /* namespace Codec */
} /* namespace Crsf */

#endif /* APPLAYER_CRSF_APP_CODEC_PORT_HPP */
