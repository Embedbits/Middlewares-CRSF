/**
 * \author Mr.Nobody
 * \file Crsf_App_Codec.cpp
 * \ingroup Crsf_App_Codec
 * \brief CRSF payload encoding and decoding.
 *
 * All multi-byte values are big endian. RC channels are packed as 11 bit
 * values, LSB first (channel 1 starts at bit 0 of the first byte).
 */

/* ============================= INCLUDES =================================== */
#include "Crsf_App_Codec.hpp"               /* Self include                   */
#include "Crsf_App_Codec_Port.hpp"          /* Own port file include          */
#include "Crsf_App_Codec_Types.h"           /* Module types definitions       */
#include <math.h>                           /* logf, expf                     */
/* ============================= TYPEDEFS =================================== */

/* ======================= FORWARD DECLARATIONS ============================= */
static crsf_MsgLength_t Get_PayloadSize( crsf_RawByte_t * const buffer, crsf_MsgLength_t bufferSize );
static crsf_MsgLength_t Get_PayloadLength( crsf_RawByte_t * const buffer, crsf_MsgLength_t bufferLength );

/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Count of bits in one byte */
static constexpr crsf_RawByte_t crsf_BitsInByte = 8u;

/** Mask of one byte */
static constexpr crsf_RawWord32_t crsf_ByteMask = 0xFFu;

/** Mask of 24 bit value */
static constexpr crsf_RawWord32_t crsf_U24Mask = 0x00FFFFFFu;

/** String terminator */
static constexpr crsf_Text_t crsf_StringEnd = '\0';

/* VTX telemetry - bit fields of the last byte */
static constexpr crsf_RawByte_t crsf_VtxPitModeMask         = 0x01u; /**< pit_mode:1        */
static constexpr crsf_RawByte_t crsf_VtxPitModeControlShift = 1u;    /**< pitmode_control:2 */
static constexpr crsf_RawByte_t crsf_VtxPitModeControlMask  = 0x03u;
static constexpr crsf_RawByte_t crsf_VtxPitModeSwitchShift  = 3u;    /**< pitmode_switch:4  */
static constexpr crsf_RawByte_t crsf_VtxPitModeSwitchMask   = 0x0Fu;

/* RC channel conversion (center 992 = 1500 us, 8 ticks = 5 us) */
static constexpr crsf_PulseUs_t crsf_ChannelCenterUs     = 1500u;
static constexpr crsf_PulseUs_t crsf_ChannelUsPerStep    = 5u;
static constexpr crsf_PulseUs_t crsf_ChannelTicksPerStep = 8u;

/* Sign bit of two's complement values, XOR with it converts between wire
   value and value with offset (see crsf_Types.h) */
static constexpr crsf_RawByte_t  crsf_SignBit8  = 0x80u;
static constexpr crsf_RawWord16_t crsf_SignBit16 = 0x8000u;
static constexpr crsf_RawWord32_t crsf_SignBit32 = 0x80000000u;

/* Barometric altitude packing (dm values with offset crsf_SignBit32) */

/** Minimal altitude (offset) in dm */
static constexpr crsf_RawWord32_t crsf_AltMinDm = 10000u;

/** Altitude of precision change in dm */
static constexpr crsf_RawWord32_t crsf_AltThresholdDm = 0x8000u - crsf_AltMinDm;

/** Maximal altitude in dm */
static constexpr crsf_RawWord32_t crsf_AltMaxDm = ( 0x7FFEu * 10u ) - 5u;

/** Maximal packed value (0xFFFF invalid) */
static constexpr crsf_RawWord16_t crsf_AltPackedMax = 0xFFFEu;

/** Meter resolution flag */
static constexpr crsf_RawWord16_t crsf_AltMeterFlag = 0x8000u;

/** Value mask of packed altitude */
static constexpr crsf_RawWord16_t crsf_AltValueMask = 0x7FFFu;

/** Decimeters in one meter */
static constexpr crsf_RawWord32_t crsf_DmInMeter = 10u;

/** Rounding of dm to m */
static constexpr crsf_RawWord32_t crsf_DmRounding = 5u;

/* Vertical speed packing (logarithmic scale) */

/** Linearity constant */
static constexpr float crsf_VSpeedKl = 100.0f;

/** Range constant */
static constexpr float crsf_VSpeedKr = 0.026f;

/** Maximal packed value */
static constexpr float crsf_VSpeedPackedMax = 127.0f;

/** Maximal unpacked magnitude [cm/s] */
static constexpr crsf_RawWord32_t crsf_VSpeedMaxCmS = 0x7FFFu;

/* ============================== MACROS ==================================== */

/* ========================= EXPORTED VARIABLES ============================= */

/* ========================== LOCAL VARIABLES =============================== */

/* ======================== EXPORTED FUNCTIONS ============================== */

/* ---------------------------- PayloadWriter ------------------------------- */

/**
 * \brief Creates writer
 *
 * \param buffer     [in]: Payload buffer
 * \param bufferSize [in]: Size of payload buffer in bytes
 */
Crsf::PayloadWriter::PayloadWriter( crsf_RawByte_t * const buffer, crsf_MsgLength_t bufferSize ) :
    buff( buffer ),
    size( Get_PayloadSize( buffer, bufferSize ) )
{
}


/** \brief Writes one byte */
void Crsf::PayloadWriter::Put_U8( crsf_RawByte_t value )
{
    if( size > position )
    {
        buff[ position ] = value;
        position++;
    }
    else
    {
        overflow = CRSF_FLAG_ACTIVE;
    }
}


/** \brief Writes 16 bit value (big endian) */
void Crsf::PayloadWriter::Put_U16( crsf_RawWord16_t value )
{
    Put_U8( static_cast<crsf_RawByte_t>( ( value >> crsf_BitsInByte ) & crsf_ByteMask ) );
    Put_U8( static_cast<crsf_RawByte_t>(   value                      & crsf_ByteMask ) );
}


/** \brief Writes lower 24 bits of value (big endian) */
void Crsf::PayloadWriter::Put_U24( crsf_RawWord32_t value )
{
    Put_U8 ( static_cast<crsf_RawByte_t>( ( value >> ( 2u * crsf_BitsInByte ) ) & crsf_ByteMask ) );
    Put_U16( static_cast<crsf_RawWord16_t>( value & 0xFFFFu ) );
}


/** \brief Writes 32 bit value (big endian) */
void Crsf::PayloadWriter::Put_U32( crsf_RawWord32_t value )
{
    Put_U16( static_cast<crsf_RawWord16_t>( value >> ( 2u * crsf_BitsInByte ) ) );
    Put_U16( static_cast<crsf_RawWord16_t>( value & 0xFFFFu ) );
}


/**
 * \brief Writes array of bytes
 *
 * \param data   [in]: Data (null pointer writes zeros)
 * \param length [in]: Count of bytes
 */
void Crsf::PayloadWriter::Put_Bytes( crsf_RawByte_t * const data, crsf_MsgLength_t length )
{
    for( crsf_MsgLength_t byteIndex = 0u; length > byteIndex; byteIndex++ )
    {
        if( nullptr != data )
        {
            Put_U8( data[ byteIndex ] );
        }
        else
        {
            Put_U8( 0u );
        }
    }
}


/**
 * \brief Writes null-terminated string (including terminator)
 *
 * \param text [in]: String (null pointer writes empty string)
 */
void Crsf::PayloadWriter::Put_String( const crsf_Text_t * const text )
{
    if( nullptr != text )
    {
        for( crsf_RawWord16_t charIndex = 0u;
             ( crsf_StringEnd     != text[ charIndex ] ) &&
             ( CRSF_FLAG_INACTIVE == overflow          );
             charIndex++ )
        {
            Put_U8( static_cast<crsf_RawByte_t>( text[ charIndex ] ) );
        }
    }
    else
    {
        /* Empty string */
    }

    Put_U8( static_cast<crsf_RawByte_t>( crsf_StringEnd ) );
}


/** \brief Returns count of written bytes */
crsf_MsgLength_t Crsf::PayloadWriter::Get_Length( void ) const
{
    return ( position );
}


/** \brief Returns \ref CRSF_FLAG_ACTIVE if some data did not fit into buffer */
crsf_FlagState_t Crsf::PayloadWriter::Get_OverflowState( void ) const
{
    return ( overflow );
}

/* ---------------------------- PayloadReader ------------------------------- */

/**
 * \brief Creates reader
 *
 * \param buffer       [in]: Payload
 * \param bufferLength [in]: Payload length in bytes
 */
Crsf::PayloadReader::PayloadReader( crsf_RawByte_t * const buffer, crsf_MsgLength_t bufferLength ) :
    buff( buffer ),
    length( Get_PayloadLength( buffer, bufferLength ) )
{
}


/** \brief Reads one byte */
crsf_RawByte_t Crsf::PayloadReader::Get_U8( void )
{
    crsf_RawByte_t value = 0u;

    if( length > position )
    {
        value = buff[ position ];
        position++;
    }
    else
    {
        underflow = CRSF_FLAG_ACTIVE;
    }

    return ( value );
}


/** \brief Reads 16 bit value (big endian) */
crsf_RawWord16_t Crsf::PayloadReader::Get_U16( void )
{
    const crsf_RawWord16_t upperByte = Get_U8();
    const crsf_RawWord16_t lowerByte = Get_U8();

    return ( static_cast<crsf_RawWord16_t>( ( upperByte << crsf_BitsInByte ) | lowerByte ) );
}


/** \brief Reads 24 bit value (big endian) */
crsf_RawWord32_t Crsf::PayloadReader::Get_U24( void )
{
    const crsf_RawWord32_t upperByte  = Get_U8();
    const crsf_RawWord32_t lowerWord  = Get_U16();

    return ( ( upperByte << ( 2u * crsf_BitsInByte ) ) | lowerWord );
}


/** \brief Reads 32 bit value (big endian) */
crsf_RawWord32_t Crsf::PayloadReader::Get_U32( void )
{
    const crsf_RawWord32_t upperWord = Get_U16();
    const crsf_RawWord32_t lowerWord = Get_U16();

    return ( ( upperWord << ( 2u * crsf_BitsInByte ) ) | lowerWord );
}


/**
 * \brief Reads array of bytes
 *
 * \param data  [out]: Buffer for data
 * \param count [in]: Count of bytes
 */
void Crsf::PayloadReader::Get_Bytes( crsf_RawByte_t * const data, crsf_MsgLength_t count )
{
    for( crsf_MsgLength_t byteIndex = 0u; count > byteIndex; byteIndex++ )
    {
        const crsf_RawByte_t value = Get_U8();

        if( nullptr != data )
        {
            data[ byteIndex ] = value;
        }
        else
        {
            /* Data are skipped */
        }
    }
}


/**
 * \brief Reads null-terminated string
 *
 * String is read up to its terminator or to the end of payload. Characters
 * which do not fit into text buffer are skipped. Text is always terminated.
 *
 * \param text     [out]: Buffer for string
 * \param textSize  [in]: Size of buffer (including terminator)
 */
void Crsf::PayloadReader::Get_String( crsf_Text_t * const text, crsf_MsgLength_t textSize )
{
    crsf_MsgLength_t textIndex = 0u;
    crsf_FlagState_t reading   = CRSF_FLAG_INACTIVE;

    if( length > position )
    {
        reading = CRSF_FLAG_ACTIVE;
    }
    else
    {
        reading = CRSF_FLAG_INACTIVE;
    }

    if( CRSF_FLAG_INACTIVE == reading )
    {
        underflow = CRSF_FLAG_ACTIVE;
    }
    else
    {
        /* String is present */
    }

    for( ; CRSF_FLAG_ACTIVE == reading; )
    {
        const crsf_Text_t character = static_cast<crsf_Text_t>( Get_U8() );

        if( ( crsf_StringEnd == character ) ||
            ( length         <= position  )    )
        {
            reading = CRSF_FLAG_INACTIVE;
        }
        else
        {
            /* Continue to terminator */
        }

        if( ( crsf_StringEnd     != character ) &&
            ( nullptr            != text      ) &&
            ( ( textIndex + 1u ) <  textSize  )    )
        {
            text[ textIndex ] = character;
            textIndex++;
        }
        else
        {
            /* Terminator or no space */
        }
    }

    if( ( nullptr != text     ) &&
        ( 0u      <  textSize )    )
    {
        text[ textIndex ] = crsf_StringEnd;
    }
    else
    {
        /* No buffer */
    }
}


/** \brief Returns count of not read bytes */
crsf_MsgLength_t Crsf::PayloadReader::Get_Remaining( void ) const
{
    return ( length - position );
}


/** \brief Returns pointer to the first not read byte */
const crsf_RawByte_t *Crsf::PayloadReader::Get_Position( void ) const
{
    const crsf_RawByte_t *positionPtr = nullptr;

    if( nullptr != buff )
    {
        positionPtr = &buff[ position ];
    }
    else
    {
        positionPtr = nullptr;
    }

    return ( positionPtr );
}


/** \brief Returns \ref CRSF_FLAG_ACTIVE if reading behind the end of payload was requested */
crsf_FlagState_t Crsf::PayloadReader::Get_UnderflowState( void ) const
{
    return ( underflow );
}

/* ------------------------------- Encoders --------------------------------- */

/** \brief Encodes 0x02 GPS payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_Gps( crsf_Gps_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U32( data.Latitude ^ crsf_SignBit32 );
    writer.Put_U32( data.Longitude ^ crsf_SignBit32 );
    writer.Put_U16( data.GroundSpeed );
    writer.Put_U16( data.Heading );
    writer.Put_U16( data.Altitude );
    writer.Put_U8 ( data.Satellites );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x03 GPS time payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_GpsTime( crsf_GpsTime_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.Year ) );
    writer.Put_U8 ( data.Month );
    writer.Put_U8 ( data.Day );
    writer.Put_U8 ( data.Hour );
    writer.Put_U8 ( data.Minute );
    writer.Put_U8 ( data.Second );
    writer.Put_U16( data.Millisecond );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x06 GPS extended payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_GpsExtended( crsf_GpsExtended_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U8 ( data.FixType );
    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.NSpeed ^ crsf_SignBit16 ) );
    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.ESpeed ^ crsf_SignBit16 ) );
    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.VSpeed ^ crsf_SignBit16 ) );
    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.HSpeedAcc ^ crsf_SignBit16 ) );
    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.TrackAcc ^ crsf_SignBit16 ) );
    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.AltEllipsoid ^ crsf_SignBit16 ) );
    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.HAcc ^ crsf_SignBit16 ) );
    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.VAcc ^ crsf_SignBit16 ) );
    writer.Put_U8 ( data.Reserved );
    writer.Put_U8 ( data.HDop );
    writer.Put_U8 ( data.VDop );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x07 Vario payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_Vario( crsf_Vario_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.VSpeed ^ crsf_SignBit16 ) );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x08 Battery payload (capacity is limited to 24 bits), returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_Battery( crsf_Battery_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.Voltage ^ crsf_SignBit16 ) );
    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.Current ^ crsf_SignBit16 ) );
    crsf_RawWord32_t capacityUsed = data.CapacityUsed;
    if( crsf_U24Mask < capacityUsed )
    {
        capacityUsed = crsf_U24Mask;
    }
    else
    {
        capacityUsed = data.CapacityUsed;
    }
    writer.Put_U24( capacityUsed );
    writer.Put_U8 ( data.Remaining );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x09 Barometric altitude payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_BaroAltitude( crsf_BaroAltitude_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U16( data.AltitudePacked );
    writer.Put_U8 ( static_cast<crsf_RawByte_t>( data.VerticalSpeedPacked ^ crsf_SignBit8 ) );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x0B Heartbeat payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_Heartbeat( crsf_Heartbeat_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.OriginAddress ) );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x10 VTX telemetry payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_VtxTelemetry( crsf_VtxTelemetry_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    const crsf_RawByte_t pitModeByte = static_cast<crsf_RawByte_t>(
          (   data.PitMode        & crsf_VtxPitModeMask )
        | ( ( data.PitModeControl & crsf_VtxPitModeControlMask ) << crsf_VtxPitModeControlShift )
        | ( ( data.PitModeSwitch  & crsf_VtxPitModeSwitchMask  ) << crsf_VtxPitModeSwitchShift  ) );

    writer.Put_U8 ( data.OriginAddress );
    writer.Put_U8 ( data.PowerDbm );
    writer.Put_U16( data.FrequencyMhz );
    writer.Put_U8 ( pitModeByte );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x14 Link statistics payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_LinkStatistics( crsf_LinkStatistics_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U8( data.UpRssiAnt1 );
    writer.Put_U8( data.UpRssiAnt2 );
    writer.Put_U8( data.UpLinkQuality );
    writer.Put_U8( static_cast<crsf_RawByte_t>( data.UpSnr ^ crsf_SignBit8 ) );
    writer.Put_U8( data.ActiveAntenna );
    writer.Put_U8( data.RfProfile );
    writer.Put_U8( data.UpRfPower );
    writer.Put_U8( data.DownRssi );
    writer.Put_U8( data.DownLinkQuality );
    writer.Put_U8( static_cast<crsf_RawByte_t>( data.DownSnr ^ crsf_SignBit8 ) );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x16 RC channels packed payload (values limited to 11 bits), returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_RcChannels( crsf_RcChannels_t &data, crsf_RawByte_t * const payload )
{
    crsf_MsgLength_t payloadLen = 0u;

    if( nullptr != payload )
    {
        crsf_RawWord32_t bitBuffer = 0u;
        crsf_RawByte_t  bitsCount = 0u;

        for( crsf_ChannelIndex_t channelIndex = 0u; CRSF_RC_CHANNELS_CNT > channelIndex; channelIndex++ )
        {
            crsf_RawWord16_t channelValue = data.Channels[ channelIndex ];
            if( CRSF_RC_CHANNEL_VALUE_MAX < channelValue )
            {
                channelValue = CRSF_RC_CHANNEL_VALUE_MAX;
            }
            else
            {
                channelValue = data.Channels[ channelIndex ];
            }

            bitBuffer |= static_cast<crsf_RawWord32_t>( channelValue ) << bitsCount;
            bitsCount += CRSF_RC_CHANNEL_BITS;

            for( ; crsf_BitsInByte <= bitsCount; )
            {
                payload[ payloadLen ] = static_cast<crsf_RawByte_t>( bitBuffer & crsf_ByteMask );
                payloadLen++;

                bitBuffer >>= crsf_BitsInByte;
                bitsCount  -= crsf_BitsInByte;
            }
        }
    }
    else
    {
        /* Null pointer has been assigned */
    }

    return ( payloadLen );
}


/** \brief Encodes 0x1C Link statistics RX payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_LinkStatisticsRx( crsf_LinkStatisticsRx_t &data,
                                                       crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U8( data.RssiDb );
    writer.Put_U8( data.RssiPercent );
    writer.Put_U8( data.LinkQuality );
    writer.Put_U8( static_cast<crsf_RawByte_t>( data.Snr ^ crsf_SignBit8 ) );
    writer.Put_U8( data.RfPowerDb );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x1D Link statistics TX payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_LinkStatisticsTx( crsf_LinkStatisticsTx_t &data,
                                                       crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U8( data.RssiDb );
    writer.Put_U8( data.RssiPercent );
    writer.Put_U8( data.LinkQuality );
    writer.Put_U8( static_cast<crsf_RawByte_t>( data.Snr ^ crsf_SignBit8 ) );
    writer.Put_U8( data.RfPowerDb );
    writer.Put_U8( data.Fps );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x1E Attitude payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_Attitude( crsf_Attitude_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.Pitch ^ crsf_SignBit16 ) );
    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.Roll ^ crsf_SignBit16 ) );
    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.Yaw ^ crsf_SignBit16 ) );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0x1F MAVLink FC payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_MavLinkFc( crsf_MavLinkFc_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U16( static_cast<crsf_RawWord16_t>( data.Airspeed ^ crsf_SignBit16 ) );
    writer.Put_U8 ( data.BaseMode );
    writer.Put_U32( data.CustomMode );
    writer.Put_U8 ( data.AutopilotType );
    writer.Put_U8 ( data.FirmwareType );

    return ( writer.Get_Length() );
}


/**
 * \brief Encodes 0x21 Flight mode payload
 *
 * \param name    [in]: Null-terminated flight mode name, truncated to
 *                      CRSF_STRING_MAX_LEN - 1 characters
 * \param payload [out]: Payload buffer
 *
 * \return Payload length (including terminator)
 */
crsf_MsgLength_t Crsf::Codec::Encode_FlightMode( const crsf_Text_t * const name, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_STRING_MAX_LEN - 1u );

    writer.Put_String( name );

    crsf_MsgLength_t       payloadLen    = writer.Get_Length();
    const crsf_FlagState_t overflowState = writer.Get_OverflowState();

    if( ( CRSF_FLAG_ACTIVE == overflowState ) &&
        ( nullptr          != payload       )    )
    {
        /* Terminate truncated string */
        payload[ payloadLen ] = static_cast<crsf_RawByte_t>( crsf_StringEnd );
        payloadLen++;
    }
    else
    {
        /* String fits */
    }

    return ( payloadLen );
}


/** \brief Encodes 0x22 ESP_NOW payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_EspNow( crsf_EspNow_t &data, crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U8   ( data.SeatPosition );
    writer.Put_U8   ( data.CurrentLap );
    writer.Put_Bytes( reinterpret_cast<crsf_RawByte_t *>( data.LapTime1 ), CRSF_ESP_NOW_LAP_TIME_LEN );
    writer.Put_Bytes( reinterpret_cast<crsf_RawByte_t *>( data.LapTime2 ), CRSF_ESP_NOW_LAP_TIME_LEN );
    writer.Put_Bytes( reinterpret_cast<crsf_RawByte_t *>( data.FreeText ), CRSF_ESP_NOW_FREE_TEXT_LEN );

    return ( writer.Get_Length() );
}


/**
 * \brief Encodes 0x3A.0x10 Timing correction payload (extended frame,
 *        payload starts by sub-type)
 *
 * \return Payload length
 */
crsf_MsgLength_t Crsf::Codec::Encode_TimingCorrection( crsf_TimingCorrection_t &data,
                                                       crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_EXT_PAYLOAD_MAX_LEN );

    writer.Put_U8 ( CRSF_REMOTE_SUBTYPE_TIMING_CORRECTION );
    writer.Put_U32( data.UpdateInterval );
    writer.Put_U32( data.Offset ^ crsf_SignBit32 );

    return ( writer.Get_Length() );
}


/** \brief Encodes 0xAC MAVLink system status payload, returns payload length */
crsf_MsgLength_t Crsf::Codec::Encode_MavLinkSysStatus( crsf_MavLinkSysStatus_t &data,
                                                       crsf_RawByte_t * const payload )
{
    PayloadWriter writer( payload, CRSF_PAYLOAD_MAX_LEN );

    writer.Put_U32( data.SensorPresent );
    writer.Put_U32( data.SensorEnabled );
    writer.Put_U32( data.SensorHealth );

    return ( writer.Get_Length() );
}

/* ------------------------------- Decoders --------------------------------- */

/** \brief Decodes 0x02 GPS payload */
crsf_RequestState_t Crsf::Codec::Decode_Gps( crsf_RawByte_t * const payload,
                                             crsf_MsgLength_t payloadLen,
                                             crsf_Gps_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr != payload    ) &&
        ( gpsLen  <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.Latitude    = ( reader.Get_U32() ^ crsf_SignBit32 );
        data.Longitude   = ( reader.Get_U32() ^ crsf_SignBit32 );
        data.GroundSpeed = reader.Get_U16();
        data.Heading     = reader.Get_U16();
        data.Altitude    = reader.Get_U16();
        data.Satellites  = reader.Get_U8();

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x03 GPS time payload */
crsf_RequestState_t Crsf::Codec::Decode_GpsTime( crsf_RawByte_t * const payload,
                                                 crsf_MsgLength_t payloadLen,
                                                 crsf_GpsTime_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr    != payload    ) &&
        ( gpsTimeLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.Year        = reader.Get_U16();
        data.Month       = reader.Get_U8();
        data.Day         = reader.Get_U8();
        data.Hour        = reader.Get_U8();
        data.Minute      = reader.Get_U8();
        data.Second      = reader.Get_U8();
        data.Millisecond = reader.Get_U16();

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x06 GPS extended payload */
crsf_RequestState_t Crsf::Codec::Decode_GpsExtended( crsf_RawByte_t * const payload,
                                                     crsf_MsgLength_t payloadLen,
                                                     crsf_GpsExtended_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr        != payload    ) &&
        ( gpsExtendedLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.FixType      = reader.Get_U8();
        data.NSpeed       = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.ESpeed       = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.VSpeed       = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.HSpeedAcc    = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.TrackAcc     = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.AltEllipsoid = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.HAcc         = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.VAcc         = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.Reserved     = reader.Get_U8();
        data.HDop         = reader.Get_U8();
        data.VDop         = reader.Get_U8();

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x07 Vario payload */
crsf_RequestState_t Crsf::Codec::Decode_Vario( crsf_RawByte_t * const payload,
                                               crsf_MsgLength_t payloadLen,
                                               crsf_Vario_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr  != payload    ) &&
        ( varioLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.VSpeed = ( reader.Get_U16() ^ crsf_SignBit16 );

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x08 Battery payload */
crsf_RequestState_t Crsf::Codec::Decode_Battery( crsf_RawByte_t * const payload,
                                                 crsf_MsgLength_t payloadLen,
                                                 crsf_Battery_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr    != payload    ) &&
        ( batteryLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.Voltage      = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.Current      = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.CapacityUsed = reader.Get_U24();
        data.Remaining    = reader.Get_U8();

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x09 Barometric altitude payload */
crsf_RequestState_t Crsf::Codec::Decode_BaroAltitude( crsf_RawByte_t * const payload,
                                                      crsf_MsgLength_t payloadLen,
                                                      crsf_BaroAltitude_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr         != payload    ) &&
        ( baroAltitudeLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.AltitudePacked      = reader.Get_U16();
        data.VerticalSpeedPacked = ( reader.Get_U8() ^ crsf_SignBit8 );

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x0B Heartbeat payload */
crsf_RequestState_t Crsf::Codec::Decode_Heartbeat( crsf_RawByte_t * const payload,
                                                   crsf_MsgLength_t payloadLen,
                                                   crsf_Heartbeat_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr      != payload    ) &&
        ( heartbeatLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.OriginAddress = reader.Get_U16();

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x10 VTX telemetry payload */
crsf_RequestState_t Crsf::Codec::Decode_VtxTelemetry( crsf_RawByte_t * const payload,
                                                      crsf_MsgLength_t payloadLen,
                                                      crsf_VtxTelemetry_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr         != payload    ) &&
        ( vtxTelemetryLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.OriginAddress = reader.Get_U8();
        data.PowerDbm      = reader.Get_U8();
        data.FrequencyMhz  = reader.Get_U16();

        const crsf_RawByte_t pitModeByte = reader.Get_U8();

        data.PitMode        =   pitModeByte                                  & crsf_VtxPitModeMask;
        data.PitModeControl = ( pitModeByte >> crsf_VtxPitModeControlShift ) & crsf_VtxPitModeControlMask;
        data.PitModeSwitch  = ( pitModeByte >> crsf_VtxPitModeSwitchShift  ) & crsf_VtxPitModeSwitchMask;

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x14 Link statistics payload */
crsf_RequestState_t Crsf::Codec::Decode_LinkStatistics( crsf_RawByte_t * const payload,
                                                        crsf_MsgLength_t payloadLen,
                                                        crsf_LinkStatistics_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr           != payload    ) &&
        ( linkStatisticsLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.UpRssiAnt1      = reader.Get_U8();
        data.UpRssiAnt2      = reader.Get_U8();
        data.UpLinkQuality   = reader.Get_U8();
        data.UpSnr           = ( reader.Get_U8() ^ crsf_SignBit8 );
        data.ActiveAntenna   = reader.Get_U8();
        data.RfProfile       = reader.Get_U8();
        data.UpRfPower       = reader.Get_U8();
        data.DownRssi        = reader.Get_U8();
        data.DownLinkQuality = reader.Get_U8();
        data.DownSnr         = ( reader.Get_U8() ^ crsf_SignBit8 );

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x16 RC channels packed payload */
crsf_RequestState_t Crsf::Codec::Decode_RcChannels( crsf_RawByte_t * const payload,
                                                    crsf_MsgLength_t payloadLen,
                                                    crsf_RcChannels_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr       != payload    ) &&
        ( rcChannelsLen <= payloadLen )    )
    {
        crsf_RawWord32_t         bitBuffer = 0u;
        crsf_RawByte_t          bitsCount = 0u;
        crsf_MsgLength_t byteIndex = 0u;

        for( crsf_ChannelIndex_t channelIndex = 0u; CRSF_RC_CHANNELS_CNT > channelIndex; channelIndex++ )
        {
            for( ; CRSF_RC_CHANNEL_BITS > bitsCount; )
            {
                bitBuffer |= static_cast<crsf_RawWord32_t>( payload[ byteIndex ] ) << bitsCount;
                bitsCount += crsf_BitsInByte;
                byteIndex++;
            }

            data.Channels[ channelIndex ] = static_cast<crsf_RawWord16_t>( bitBuffer & CRSF_RC_CHANNEL_VALUE_MAX );

            bitBuffer >>= CRSF_RC_CHANNEL_BITS;
            bitsCount  -= CRSF_RC_CHANNEL_BITS;
        }

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x1C Link statistics RX payload */
crsf_RequestState_t Crsf::Codec::Decode_LinkStatisticsRx( crsf_RawByte_t * const payload,
                                                          crsf_MsgLength_t payloadLen,
                                                          crsf_LinkStatisticsRx_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr             != payload    ) &&
        ( linkStatisticsRxLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.RssiDb      = reader.Get_U8();
        data.RssiPercent = reader.Get_U8();
        data.LinkQuality = reader.Get_U8();
        data.Snr         = ( reader.Get_U8() ^ crsf_SignBit8 );
        data.RfPowerDb   = reader.Get_U8();

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x1D Link statistics TX payload */
crsf_RequestState_t Crsf::Codec::Decode_LinkStatisticsTx( crsf_RawByte_t * const payload,
                                                          crsf_MsgLength_t payloadLen,
                                                          crsf_LinkStatisticsTx_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr             != payload    ) &&
        ( linkStatisticsTxLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.RssiDb      = reader.Get_U8();
        data.RssiPercent = reader.Get_U8();
        data.LinkQuality = reader.Get_U8();
        data.Snr         = ( reader.Get_U8() ^ crsf_SignBit8 );
        data.RfPowerDb   = reader.Get_U8();
        data.Fps         = reader.Get_U8();

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x1E Attitude payload */
crsf_RequestState_t Crsf::Codec::Decode_Attitude( crsf_RawByte_t * const payload,
                                                  crsf_MsgLength_t payloadLen,
                                                  crsf_Attitude_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr     != payload    ) &&
        ( attitudeLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.Pitch = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.Roll  = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.Yaw   = ( reader.Get_U16() ^ crsf_SignBit16 );

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x1F MAVLink FC payload */
crsf_RequestState_t Crsf::Codec::Decode_MavLinkFc( crsf_RawByte_t * const payload,
                                                   crsf_MsgLength_t payloadLen,
                                                   crsf_MavLinkFc_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr      != payload    ) &&
        ( mavLinkFcLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.Airspeed      = ( reader.Get_U16() ^ crsf_SignBit16 );
        data.BaseMode      = reader.Get_U8();
        data.CustomMode    = reader.Get_U32();
        data.AutopilotType = static_cast<crsf_MavAutopilotType_t>( reader.Get_U8() );
        data.FirmwareType  = static_cast<crsf_MavVehicleType_t>( reader.Get_U8() );

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/**
 * \brief Decodes 0x21 Flight mode payload
 *
 * Missing terminator is tolerated (string ends with payload). Empty payload
 * is invalid.
 */
crsf_RequestState_t Crsf::Codec::Decode_FlightMode( crsf_RawByte_t * const payload,
                                                    crsf_MsgLength_t payloadLen,
                                                    crsf_FlightMode_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr != payload    ) &&
        ( 0u      <  payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        reader.Get_String( data.Name, CRSF_STRING_MAX_LEN );

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x22 ESP_NOW payload */
crsf_RequestState_t Crsf::Codec::Decode_EspNow( crsf_RawByte_t * const payload,
                                                crsf_MsgLength_t payloadLen,
                                                crsf_EspNow_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr   != payload    ) &&
        ( espNowLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.SeatPosition = reader.Get_U8();
        data.CurrentLap   = reader.Get_U8();
        reader.Get_Bytes( reinterpret_cast<crsf_RawByte_t *>( data.LapTime1 ), CRSF_ESP_NOW_LAP_TIME_LEN );
        reader.Get_Bytes( reinterpret_cast<crsf_RawByte_t *>( data.LapTime2 ), CRSF_ESP_NOW_LAP_TIME_LEN );
        reader.Get_Bytes( reinterpret_cast<crsf_RawByte_t *>( data.FreeText ), CRSF_ESP_NOW_FREE_TEXT_LEN );

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}


/** \brief Decodes 0x3A Remote related payload of sub-type 0x10 Timing correction */
crsf_RequestState_t Crsf::Codec::Decode_TimingCorrection( crsf_RawByte_t * const payload,
                                                          crsf_MsgLength_t payloadLen,
                                                          crsf_TimingCorrection_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr                               != payload       ) &&
        ( timingCorrectionLen                   <= payloadLen    ) &&
        ( CRSF_REMOTE_SUBTYPE_TIMING_CORRECTION == payload[ 0u ] )    )
    {
        PayloadReader reader( payload, payloadLen );

        (void)reader.Get_U8();
        data.UpdateInterval = reader.Get_U32();
        data.Offset         = ( reader.Get_U32() ^ crsf_SignBit32 );

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short or other sub-type */
    }

    return ( retState );
}


/** \brief Decodes 0xAC MAVLink system status payload */
crsf_RequestState_t Crsf::Codec::Decode_MavLinkSysStatus( crsf_RawByte_t * const payload,
                                                          crsf_MsgLength_t payloadLen,
                                                          crsf_MavLinkSysStatus_t &data )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( ( nullptr             != payload    ) &&
        ( mavLinkSysStatusLen <= payloadLen )    )
    {
        PayloadReader reader( payload, payloadLen );

        data.SensorPresent = reader.Get_U32();
        data.SensorEnabled = reader.Get_U32();
        data.SensorHealth  = reader.Get_U32();

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Payload too short */
    }

    return ( retState );
}

/* ------------------------------ Conversions ------------------------------- */

/**
 * \brief Converts raw RC channel value to pulse width
 *
 * \param channelValue [in]: Raw channel value (992 = center)
 *
 * \return Pulse width in us ((x - 992) * 5 / 8 + 1500)
 */
crsf_PulseUs_t Crsf::Codec::Get_ChannelUs( crsf_RcChannelValue_t channelValue )
{
    crsf_PulseUs_t pulseUs = crsf_ChannelCenterUs;

    if( CRSF_RC_CHANNEL_VALUE_CENTER <= channelValue )
    {
        const crsf_PulseUs_t ticks = channelValue - CRSF_RC_CHANNEL_VALUE_CENTER;

        pulseUs += ( ticks * crsf_ChannelUsPerStep ) / crsf_ChannelTicksPerStep;
    }
    else
    {
        const crsf_PulseUs_t ticks = CRSF_RC_CHANNEL_VALUE_CENTER - channelValue;

        pulseUs -= ( ticks * crsf_ChannelUsPerStep ) / crsf_ChannelTicksPerStep;
    }

    return ( pulseUs );
}


/**
 * \brief Converts pulse width to raw RC channel value
 *
 * \param pulseUs [in]: Pulse width in us
 *
 * \return Raw channel value ((x - 1500) * 8 / 5 + 992), limited to 0 - 2047
 */
crsf_RcChannelValue_t Crsf::Codec::Get_ChannelValue( crsf_PulseUs_t pulseUs )
{
    crsf_RawWord32_t channelValue = CRSF_RC_CHANNEL_VALUE_CENTER;

    if( crsf_ChannelCenterUs <= pulseUs )
    {
        channelValue += ( ( pulseUs - crsf_ChannelCenterUs ) * crsf_ChannelTicksPerStep ) / crsf_ChannelUsPerStep;
    }
    else
    {
        const crsf_PulseUs_t   pulseBelow = crsf_ChannelCenterUs - pulseUs;
        const crsf_RawWord32_t steps      = ( pulseBelow * crsf_ChannelTicksPerStep ) / crsf_ChannelUsPerStep;

        if( CRSF_RC_CHANNEL_VALUE_CENTER > steps )
        {
            channelValue = CRSF_RC_CHANNEL_VALUE_CENTER - steps;
        }
        else
        {
            channelValue = 0u;
        }
    }

    if( CRSF_RC_CHANNEL_VALUE_MAX < channelValue )
    {
        channelValue = CRSF_RC_CHANNEL_VALUE_MAX;
    }
    else
    {
        /* Value in range */
    }

    return ( static_cast<crsf_RcChannelValue_t>( channelValue ) );
}


/**
 * \brief Packs altitude for 0x09 Barometric altitude frame
 *
 * Altitude below 2276.7 m is sent in dm with offset 10000 dm, higher altitude
 * in meters with MSB set. Range is -1000 m ... 32766 m.
 *
 * \param altitudeDm [in]: Altitude above start point in dm
 *
 * \return Packed altitude
 */
crsf_AltitudePacked_t Crsf::Codec::Get_AltitudePacked( crsf_AltitudeDm_t altitudeDm )
{
    /* altitudeDm is dm with offset crsf_SignBit32 */
    const crsf_AltitudeDm_t minOffsetDm = crsf_SignBit32 - crsf_AltMinDm;
    crsf_AltitudePacked_t   altitudePacked = 0u;

    if( minOffsetDm > altitudeDm )
    {
        altitudePacked = 0u;
    }
    else if( ( crsf_SignBit32 + crsf_AltMaxDm ) < altitudeDm )
    {
        altitudePacked = crsf_AltPackedMax;
    }
    else if( ( crsf_SignBit32 + crsf_AltThresholdDm ) > altitudeDm )
    {
        altitudePacked = static_cast<crsf_AltitudePacked_t>( altitudeDm - minOffsetDm );
    }
    else
    {
        const crsf_RawWord32_t altitudeM = ( ( altitudeDm - crsf_SignBit32 ) + crsf_DmRounding ) / crsf_DmInMeter;

        altitudePacked = static_cast<crsf_AltitudePacked_t>( altitudeM | crsf_AltMeterFlag );
    }

    return ( altitudePacked );
}


/**
 * \brief Unpacks altitude of 0x09 Barometric altitude frame
 *
 * \param altitudePacked [in]: Packed altitude
 *
 * \return Altitude above start point in dm
 */
crsf_AltitudeDm_t Crsf::Codec::Get_AltitudeDm( crsf_AltitudePacked_t altitudePacked )
{
    /* Result is dm with offset crsf_SignBit32 */
    crsf_AltitudeDm_t altitudeDm = crsf_SignBit32;

    if( 0u != ( altitudePacked & crsf_AltMeterFlag ) )
    {
        const crsf_RawWord32_t altitudeM = static_cast<crsf_RawWord32_t>( altitudePacked & crsf_AltValueMask );

        altitudeDm = crsf_SignBit32 + ( altitudeM * crsf_DmInMeter );
    }
    else
    {
        altitudeDm = ( crsf_SignBit32 - crsf_AltMinDm ) + static_cast<crsf_RawWord32_t>( altitudePacked );
    }

    return ( altitudeDm );
}


/**
 * \brief Packs vertical speed for 0x09 Barometric altitude frame
 *
 * Logarithmic scale: packed = ln( |v| / 100 + 1 ) / 0.026 (sign of v). Range is
 * approximately +-2500 cm/s, precision 3 cm/s at low speed.
 *
 * \param verticalSpeedCmS [in]: Vertical speed in cm/s
 *
 * \return Packed vertical speed
 */
crsf_VerticalSpeedPacked_t Crsf::Codec::Get_VerticalSpeedPacked( crsf_Speed_t verticalSpeedCmS )
{
    /* Input is speed with offset 0x8000, the sign is taken from the speed itself */
    const float speed    = static_cast<float>( verticalSpeedCmS ) - static_cast<float>( crsf_SignBit16 );
    float       absSpeed = speed;

    if( 0.0f > speed )
    {
        absSpeed = -speed;
    }
    else
    {
        absSpeed = speed;
    }

    float packed = logf( ( absSpeed / crsf_VSpeedKl ) + 1.0f ) / crsf_VSpeedKr;

    if( crsf_VSpeedPackedMax < packed )
    {
        packed = crsf_VSpeedPackedMax;
    }
    else
    {
        /* Value in range */
    }

    const crsf_RawByte_t       packedAbs           = static_cast<crsf_RawByte_t>( packed );
    crsf_VerticalSpeedPacked_t verticalSpeedPacked = crsf_SignBit8;

    if( 0.0f > speed )
    {
        verticalSpeedPacked = static_cast<crsf_VerticalSpeedPacked_t>( crsf_SignBit8 - packedAbs );
    }
    else
    {
        verticalSpeedPacked = static_cast<crsf_VerticalSpeedPacked_t>( crsf_SignBit8 + packedAbs );
    }

    return ( verticalSpeedPacked );
}


/**
 * \brief Unpacks vertical speed of 0x09 Barometric altitude frame
 *
 * v = ( e^( |packed| * 0.026 ) - 1 ) * 100 (sign of packed). Note: the formula
 * in the specification misplaces the parenthesis, this is the exact inverse
 * function of packing.
 *
 * \param verticalSpeedPacked [in]: Packed vertical speed
 *
 * \return Vertical speed in cm/s
 */
crsf_Speed_t Crsf::Codec::Get_VerticalSpeedCmS( crsf_VerticalSpeedPacked_t verticalSpeedPacked )
{
    /* Input is packed value with offset crsf_SignBit8, the sign is taken from the packed value */
    const float packed    = static_cast<float>( verticalSpeedPacked ) - static_cast<float>( crsf_SignBit8 );
    float       absPacked = packed;

    if( 0.0f > packed )
    {
        absPacked = -packed;
    }
    else
    {
        absPacked = packed;
    }

    float speed = ( expf( absPacked * crsf_VSpeedKr ) - 1.0f ) * crsf_VSpeedKl;

    if( static_cast<float>( crsf_VSpeedMaxCmS ) < speed )
    {
        speed = static_cast<float>( crsf_VSpeedMaxCmS );
    }
    else
    {
        /* Value in range */
    }

    const crsf_RawWord32_t speedAbs   = static_cast<crsf_RawWord32_t>( speed );
    crsf_Speed_t           speedValue = crsf_SignBit16;

    if( 0.0f > packed )
    {
        speedValue = static_cast<crsf_Speed_t>( crsf_SignBit16 - speedAbs );
    }
    else
    {
        speedValue = static_cast<crsf_Speed_t>( crsf_SignBit16 + speedAbs );
    }

    return ( speedValue );
}

/* ========================== LOCAL FUNCTIONS =============================== */

/**
 * \brief Returns usable size of payload buffer of writer
 *
 * \param buffer     [in]: Payload buffer (can be null)
 * \param bufferSize [in]: Size of payload buffer in bytes
 *
 * \return Size of buffer, 0 for null buffer
 */
static crsf_MsgLength_t Get_PayloadSize( crsf_RawByte_t * const buffer, crsf_MsgLength_t bufferSize )
{
    crsf_MsgLength_t size = 0u;

    if( nullptr != buffer )
    {
        size = bufferSize;
    }
    else
    {
        size = 0u;
    }

    return ( size );
}


/**
 * \brief Returns readable length of payload of reader
 *
 * \param buffer       [in]: Payload (can be null)
 * \param bufferLength [in]: Payload length in bytes
 *
 * \return Length of payload, 0 for null payload
 */
static crsf_MsgLength_t Get_PayloadLength( crsf_RawByte_t * const buffer, crsf_MsgLength_t bufferLength )
{
    crsf_MsgLength_t length = 0u;

    if( nullptr != buffer )
    {
        length = bufferLength;
    }
    else
    {
        length = 0u;
    }

    return ( length );
}

/* =============================== TASKS ==================================== */
