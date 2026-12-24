/**
 * \author Mr.Nobody
 * \file Crsf_App_Params.cpp
 * \ingroup Crsf_App_Params
 * \brief CRSF device parameters - 0x28 ping, 0x29 device information,
 *        0x2B parameter entry, 0x2C parameter read, 0x2D parameter write.
 *
 * Parameter entry (all chunks together):
 *
 * | Type           | Entry                                                                         |
 * |----------------|-------------------------------------------------------------------------------|
 * | all            | parent folder, data type (bit 7 = hidden), name\0, type specific part:        |
 * | FLOAT          | value, min, max, default (INT32), decimal point (UINT8), step (INT32), unit\0 |
 * | TEXT_SELECTION | options\0, value, min, max, default (UINT8), unit\0                           |
 * | STRING         | value\0, maximal length (UINT8)                                               |
 * | FOLDER         | children parameter numbers, 0xFF                                              |
 * | INFO           | info\0                                                                        |
 * | COMMAND        | status (UINT8), timeout (UINT8, 100 ms), info\0                               |
 * | OUT_OF_RANGE   | -                                                                             |
 */

/* ============================= INCLUDES =================================== */
#include "Crsf_App_Params.hpp"              /* Self include                   */
#include "Crsf_App_Params_Port.hpp"         /* Own port file include          */
#include "Crsf_App_Params_Types.h"          /* Module types definitions       */
#include "Crsf_App_Codec_Port.hpp"          /* Payload writer / reader        */
/* ============================= TYPEDEFS =================================== */

/* ======================= FORWARD DECLARATIONS ============================= */

static crsf_ParamCount_t Get_ParamsCount( crsf_ParamConfig_t * const paramsConfig,
                                          crsf_ParamCount_t paramsCount );

/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Length of 0x2C Parameter read payload (parameter number and chunk number) */
static constexpr crsf_MsgLength_t crsf_ParamReadLen = 2u;

/** Minimal length of 0x2D Parameter write payload (parameter number) */
static constexpr crsf_MsgLength_t crsf_ParamWriteMinLen = 1u;

/** Length of entry frame header (parameter number and chunks remaining) */
static constexpr crsf_MsgLength_t crsf_EntryHeaderLen = 2u;

/** Root folder parameter number */
static constexpr crsf_ParamNumber_t crsf_RootFolder = 0u;

/** Separator of text selection options */
static constexpr crsf_Text_t crsf_OptionsSeparator = ';';

/** String terminator */
static constexpr crsf_Text_t crsf_StringEnd = '\0';

/** Maximal value of UINT8 field */
static constexpr crsf_RawWord32_t crsf_Uint8Max = 0xFFu;

/* ============================== MACROS ==================================== */

/* ========================= EXPORTED VARIABLES ============================= */

/* ========================== LOCAL VARIABLES =============================== */

/* ======================== EXPORTED FUNCTIONS ============================== */

/**
 * \brief Constructor of parameters handler
 *
 * \param deviceInfo   [in]: Device information (object shall exist during the
 *                           whole life of handler)
 * \param paramsConfig [in]: Configuration of parameters, item 0 is parameter 1
 * \param paramsCount  [in]: Count of parameters (maximally \ref paramsCountMax)
 */
Crsf::AppLayer::Params::Params( crsf_DeviceInfo_t &deviceInfo,
                                crsf_ParamConfig_t * const paramsConfig,
                                crsf_ParamCount_t paramsCount ) :
    deviceInformation( deviceInfo ),
    params( paramsConfig ),
    paramsCnt( Get_ParamsCount( paramsConfig, paramsCount ) )
{
}


/** \brief Handler processes ping, parameter read and parameter write */
crsf_FrameTypeStatus_t Crsf::AppLayer::Params::Get_FrameTypeStatus( crsf_FrameType_t frameType ) const
{
    crsf_FrameTypeStatus_t status = CRSF_FRAMETYPE_NOT_SUPPORTED;

    if( ( CRSF_FRAMETYPE_PARAM_PING  == frameType ) ||
        ( CRSF_FRAMETYPE_PARAM_READ  == frameType ) ||
        ( CRSF_FRAMETYPE_PARAM_WRITE == frameType )    )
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
 * \brief Processes parameter request
 *
 * \param frame  [in]: Received frame
 * \param sender [in]: Interface used for response
 */
void Crsf::AppLayer::Params::Process_Frame( crsf_Frame_t &frame, FrameSender &sender )
{
    if( CRSF_FRAMETYPE_PARAM_PING == frame.Type )
    {
        Process_Ping( frame, sender );
    }
    else if( CRSF_FRAMETYPE_PARAM_READ == frame.Type )
    {
        Process_Read( frame, sender );
    }
    else if( CRSF_FRAMETYPE_PARAM_WRITE == frame.Type )
    {
        Process_Write( frame, sender );
    }
    else
    {
        /* Frame type not processed by the handler */
    }
}


/**
 * \brief Sends entry update requested by \ref Request_EntryUpdate
 *
 * \param taskTime [in]: Not used
 * \param sender   [in]: Interface used for sending
 */
void Crsf::AppLayer::Params::Task( crsf_Time_t taskTime, FrameSender &sender )
{
    (void)taskTime;

    if( CRSF_FLAG_ACTIVE == updatePending )
    {
        updatePending = CRSF_FLAG_INACTIVE;

        Send_Entry( updateDestAddr, updateParamNumber, 0u, sender );
    }
    else
    {
        /* No update requested */
    }
}


/**
 * \brief Requests sending of actual parameter entry (chunk 0) in next task
 *
 * Used eg. when status of COMMAND parameter changes (PROGRESS -> READY).
 *
 * \param paramNumber [in]: Parameter number
 * \param destAddr    [in]: Destination (host which wrote the parameter)
 *
 * \return \ref CRSF_REQUEST_ERROR for invalid parameter number
 */
crsf_RequestState_t Crsf::AppLayer::Params::Request_EntryUpdate( crsf_ParamNumber_t paramNumber,
                                                                 crsf_DeviceAddr_t destAddr )
{
    crsf_RequestState_t retState = CRSF_REQUEST_ERROR;

    if( paramsCnt >= paramNumber )
    {
        updateParamNumber = paramNumber;
        updateDestAddr    = destAddr;
        updatePending     = CRSF_FLAG_ACTIVE;

        retState = CRSF_REQUEST_OK;
    }
    else
    {
        /* Invalid parameter number */
    }

    return ( retState );
}

/* ========================== LOCAL FUNCTIONS =============================== */

/** \brief Answers ping by device information */
void Crsf::AppLayer::Params::Process_Ping( crsf_Frame_t &frame, FrameSender &sender )
{
    crsf_RawByte_t payload[ CRSF_EXT_PAYLOAD_MAX_LEN ] = { 0u };
    PayloadWriter  writer( payload, CRSF_EXT_PAYLOAD_MAX_LEN );

    writer.Put_String( deviceInformation.Name );
    writer.Put_U32   ( deviceInformation.SerialNumber );
    writer.Put_U32   ( deviceInformation.HardwareId );
    writer.Put_U32   ( deviceInformation.FirmwareId );
    writer.Put_U8    ( paramsCnt );
    writer.Put_U8    ( deviceInformation.ParameterVersion );

    (void)sender.Send_ExtFrame( CRSF_FRAMETYPE_PARAM_DEVICE_INFO, frame.OrigAddr, payload, writer.Get_Length() );
}


/** \brief Answers parameter read by requested chunk of parameter entry */
void Crsf::AppLayer::Params::Process_Read( crsf_Frame_t &frame, FrameSender &sender )
{
    if( crsf_ParamReadLen <= frame.PayloadLen )
    {
        PayloadReader reader( frame.Payload, frame.PayloadLen );

        const crsf_ParamNumber_t paramNumber = reader.Get_U8();
        const crsf_ChunkNumber_t chunkNumber = reader.Get_U8();

        Send_Entry( frame.OrigAddr, paramNumber, chunkNumber, sender );
    }
    else
    {
        /* Invalid request */
    }
}


/** \brief Writes parameter value and answers by actual parameter entry */
void Crsf::AppLayer::Params::Process_Write( crsf_Frame_t &frame, FrameSender &sender )
{
    if( crsf_ParamWriteMinLen <= frame.PayloadLen )
    {
        const crsf_ParamNumber_t paramNumber = frame.Payload[ 0u ];

        if( ( crsf_RootFolder != paramNumber ) &&
            ( paramsCnt       >= paramNumber )    )
        {
            Write_Value( params[ paramNumber - 1u ],
                         &frame.Payload[ crsf_ParamWriteMinLen ],
                         frame.PayloadLen - crsf_ParamWriteMinLen );
        }
        else
        {
            /* Root folder or not existing parameter cannot be written */
        }

        entryValid = CRSF_FLAG_INACTIVE;

        Send_Entry( frame.OrigAddr, paramNumber, 0u, sender );
    }
    else
    {
        /* Invalid request */
    }
}


/**
 * \brief Sends one chunk of parameter entry
 *
 * \param destAddr    [in]: Destination address
 * \param paramNumber [in]: Parameter number
 * \param chunkNumber [in]: Chunk number (chunk 0 rebuilds the entry)
 * \param sender      [in]: Interface used for sending
 */
void Crsf::AppLayer::Params::Send_Entry( crsf_DeviceAddr_t destAddr,
                                         crsf_ParamNumber_t paramNumber,
                                         crsf_ChunkNumber_t chunkNumber,
                                         FrameSender &sender )
{
    if( ( 0u                 == chunkNumber ) ||
        ( CRSF_FLAG_INACTIVE == entryValid  ) ||
        ( entryParamNumber   != paramNumber )    )
    {
        Build_Entry( paramNumber );
    }
    else
    {
        /* Following chunk of cached entry */
    }

    crsf_ChunkCount_t chunksCount = 1u;

    if( 0u != entryLength )
    {
        chunksCount = static_cast<crsf_ChunkCount_t>( ( entryLength + chunkSizeMax - 1u ) / chunkSizeMax );
    }
    else
    {
        chunksCount = 1u;
    }

    if( chunksCount > chunkNumber )
    {
        const crsf_ChunkOffset_t chunkOffset = static_cast<crsf_ChunkOffset_t>( chunkNumber ) * chunkSizeMax;
        crsf_MsgLength_t         chunkLength = static_cast<crsf_MsgLength_t>( entryLength - chunkOffset );

        if( ( entryLength - chunkOffset ) > chunkSizeMax )
        {
            chunkLength = chunkSizeMax;
        }
        else
        {
            chunkLength = static_cast<crsf_MsgLength_t>( entryLength - chunkOffset );
        }

        crsf_RawByte_t payload[ CRSF_EXT_PAYLOAD_MAX_LEN ] = { 0u };
        PayloadWriter  writer( payload, CRSF_EXT_PAYLOAD_MAX_LEN );

        writer.Put_U8   ( paramNumber );
        writer.Put_U8   ( static_cast<crsf_RawByte_t>( chunksCount - chunkNumber - 1u ) );
        writer.Put_Bytes( &entryBuffer[ chunkOffset ], chunkLength );

        (void)sender.Send_ExtFrame( CRSF_FRAMETYPE_PARAM_ENTRY, destAddr, payload, crsf_EntryHeaderLen + chunkLength );
    }
    else
    {
        /* Chunk does not exist */
    }
}


/**
 * \brief Builds complete entry of parameter into entry buffer
 *
 * \param paramNumber [in]: Parameter number
 */
void Crsf::AppLayer::Params::Build_Entry( crsf_ParamNumber_t paramNumber )
{
    PayloadWriter writer( entryBuffer, entrySizeMax );

    if( crsf_RootFolder == paramNumber )
    {
        writer.Put_U8    ( crsf_RootFolder );
        writer.Put_U8    ( CRSF_PARAM_FOLDER );
        writer.Put_String( deviceInformation.Name );

        for( crsf_ParamIndex_t paramIndex = 0u; paramsCnt > paramIndex; paramIndex++ )
        {
            if( crsf_RootFolder == params[ paramIndex ].ParentFolder )
            {
                writer.Put_U8( paramIndex + 1u );
            }
            else
            {
                /* Parameter in other folder */
            }
        }

        writer.Put_U8( folderListEnd );
    }
    else if( paramsCnt < paramNumber )
    {
        writer.Put_U8    ( crsf_RootFolder );
        writer.Put_U8    ( CRSF_PARAM_OUT_OF_RANGE );
        writer.Put_String( nullptr );
    }
    else
    {
        const crsf_ParamConfig_t &config   = params[ paramNumber - 1u ];
        crsf_ParamValue_t         value    = { config.Default, nullptr };
        crsf_RawByte_t            typeByte = static_cast<crsf_RawByte_t>( config.Type );

        if( nullptr != config.VisibilityGetter )
        {
            const crsf_ParamVisibility_t visibility = config.VisibilityGetter();

            if( CRSF_PARAM_HIDDEN == visibility )
            {
                typeByte |= hiddenFlag;
            }
            else
            {
                /* Parameter is visible */
            }
        }
        else
        {
            /* Parameter is always visible */
        }

        if( nullptr != config.Getter )
        {
            const crsf_RequestState_t getState = config.Getter( &value );

            if( CRSF_REQUEST_OK != getState )
            {
                /* Value not available - default is reported */
                value.Number = config.Default;
                value.Text   = nullptr;
            }
            else
            {
                /* Value read */
            }
        }
        else
        {
            /* No getter - default is reported */
        }

        writer.Put_U8    ( config.ParentFolder );
        writer.Put_U8    ( typeByte );
        writer.Put_String( config.Name );

        if( CRSF_PARAM_FLOAT == config.Type )
        {
            writer.Put_U32   ( value.Number ^ CRSF_PARAM_VALUE_OFFSET );
            writer.Put_U32   ( config.Min ^ CRSF_PARAM_VALUE_OFFSET );
            writer.Put_U32   ( config.Max ^ CRSF_PARAM_VALUE_OFFSET );
            writer.Put_U32   ( config.Default ^ CRSF_PARAM_VALUE_OFFSET );
            writer.Put_U8    ( config.DecimalPoint );
            writer.Put_U32   ( config.Step ^ CRSF_PARAM_VALUE_OFFSET );
            writer.Put_String( config.Unit );
        }
        else if( CRSF_PARAM_TEXT_SELECTION == config.Type )
        {
            const crsf_OptionsCount_t optionsCount = Get_OptionsCount( config.Options );

            writer.Put_String( config.Options );
            writer.Put_U8    ( static_cast<crsf_RawByte_t>( value.Number ) );
            writer.Put_U8    ( 0u );
            writer.Put_U8    ( static_cast<crsf_RawByte_t>( optionsCount - 1u ) );
            writer.Put_U8    ( static_cast<crsf_RawByte_t>( config.Default ) );
            writer.Put_String( config.Unit );
        }
        else if( CRSF_PARAM_STRING == config.Type )
        {
            writer.Put_String( value.Text );
            writer.Put_U8    ( static_cast<crsf_RawByte_t>( config.Max ) );
        }
        else if( CRSF_PARAM_FOLDER == config.Type )
        {
            for( crsf_ParamIndex_t paramIndex = 0u; paramsCnt > paramIndex; paramIndex++ )
            {
                if( ( paramNumber == params[ paramIndex ].ParentFolder ) &&
                    ( paramNumber != ( paramIndex + 1u )               )    )
                {
                    writer.Put_U8( paramIndex + 1u );
                }
                else
                {
                    /* Parameter in other folder */
                }
            }

            writer.Put_U8( folderListEnd );
        }
        else if( CRSF_PARAM_INFO == config.Type )
        {
            writer.Put_String( value.Text );
        }
        else if( CRSF_PARAM_COMMAND == config.Type )
        {
            writer.Put_U8    ( static_cast<crsf_RawByte_t>( value.Number ) );
            writer.Put_U8    ( static_cast<crsf_RawByte_t>( config.Max ) );
            writer.Put_String( value.Text );
        }
        else
        {
            /* Deprecated integer types are not supported - reported as out of range */
            entryBuffer[ 1u ] = CRSF_PARAM_OUT_OF_RANGE;
        }
    }

    entryLength      = writer.Get_Length();
    entryParamNumber = paramNumber;
    entryValid       = CRSF_FLAG_ACTIVE;
}


/**
 * \brief Checks written value and passes it to setter
 *
 * \param config  [in]: Parameter configuration
 * \param data    [in]: Written data (behind parameter number)
 * \param dataLen [in]: Length of written data
 */
void Crsf::AppLayer::Params::Write_Value( crsf_ParamConfig_t &config,
                                          crsf_RawByte_t * const data,
                                          crsf_MsgLength_t dataLen )
{
    PayloadReader     reader( data, dataLen );
    crsf_ParamValue_t value      = { 0u, nullptr };
    crsf_FlagState_t  valueValid = CRSF_FLAG_INACTIVE;
    crsf_FlagState_t  underflow  = CRSF_FLAG_INACTIVE;
    crsf_Text_t       text[ CRSF_EXT_PAYLOAD_MAX_LEN ] = { crsf_StringEnd };

    if( CRSF_PARAM_FLOAT == config.Type )
    {
        value.Number = reader.Get_U32() ^ CRSF_PARAM_VALUE_OFFSET;
        underflow    = reader.Get_UnderflowState();

        if( ( CRSF_FLAG_INACTIVE == underflow    ) &&
            ( config.Min         <= value.Number ) &&
            ( config.Max         >= value.Number )    )
        {
            valueValid = CRSF_FLAG_ACTIVE;
        }
        else
        {
            /* Value missing or out of range */
        }
    }
    else if( CRSF_PARAM_TEXT_SELECTION == config.Type )
    {
        value.Number = reader.Get_U8() ^ CRSF_PARAM_VALUE_OFFSET;
        underflow    = reader.Get_UnderflowState();

        const crsf_OptionsCount_t optionsCount = Get_OptionsCount( config.Options );

        if( ( CRSF_FLAG_INACTIVE                         == underflow    ) &&
            ( ( CRSF_PARAM_VALUE_OFFSET + optionsCount ) >  value.Number )    )
        {
            valueValid = CRSF_FLAG_ACTIVE;
        }
        else
        {
            /* Value missing or not existing option */
        }
    }
    else if( CRSF_PARAM_STRING == config.Type )
    {
        /* String is truncated to maximal length of parameter (plain value stored with offset) */
        const crsf_RawWord32_t maxLength = config.Max ^ CRSF_PARAM_VALUE_OFFSET;
        crsf_MsgLength_t       textSize  = sizeof( text );

        if( sizeof( text ) > maxLength )
        {
            textSize = static_cast<crsf_MsgLength_t>( maxLength + 1u );
        }
        else
        {
            textSize = sizeof( text );
        }

        reader.Get_String( text, textSize );

        value.Text = text;
        underflow  = reader.Get_UnderflowState();

        if( CRSF_FLAG_INACTIVE == underflow )
        {
            valueValid = CRSF_FLAG_ACTIVE;
        }
        else
        {
            valueValid = CRSF_FLAG_INACTIVE;
        }
    }
    else if( CRSF_PARAM_COMMAND == config.Type )
    {
        value.Number = reader.Get_U8() ^ CRSF_PARAM_VALUE_OFFSET;
        underflow    = reader.Get_UnderflowState();

        if( ( CRSF_FLAG_INACTIVE                               == underflow         ) &&
            ( ( ( CRSF_PARAM_VALUE_OFFSET + CRSF_CMD_START   ) == value.Number ) ||
              ( ( CRSF_PARAM_VALUE_OFFSET + CRSF_CMD_CONFIRM ) == value.Number ) ||
              ( ( CRSF_PARAM_VALUE_OFFSET + CRSF_CMD_CANCEL  ) == value.Number )    )    )
        {
            valueValid = CRSF_FLAG_ACTIVE;
        }
        else
        {
            /* CRSF_CMD_POLL only requests actual entry */
        }
    }
    else
    {
        /* Folder, info and unsupported types cannot be written */
        valueValid = CRSF_FLAG_INACTIVE;
    }

    if( ( CRSF_FLAG_ACTIVE == valueValid    ) &&
        ( nullptr          != config.Setter )    )
    {
        (void)config.Setter( &value );
    }
    else
    {
        /* Invalid value or read only parameter */
    }
}


/**
 * \brief Returns count of text selection options
 *
 * \param options [in]: Options separated by semicolon
 *
 * \return Count of options (at least 1)
 */
crsf_OptionsCount_t Crsf::AppLayer::Params::Get_OptionsCount( const crsf_Text_t * const options ) const
{
    crsf_OptionsCount_t optionsCount = 1u;

    if( nullptr != options )
    {
        for( crsf_CharIndex_t charIndex = 0u;
             ( crsf_StringEnd != options[ charIndex ] ) &&
             ( crsf_Uint8Max  >  optionsCount         );
             charIndex++ )
        {
            if( crsf_OptionsSeparator == options[ charIndex ] )
            {
                optionsCount++;
            }
            else
            {
                /* Option text */
            }
        }
    }
    else
    {
        /* No options */
    }

    return ( optionsCount );
}


/**
 * \brief Returns count of configured parameters
 *
 * \param paramsConfig [in]: Configuration of parameters (can be null)
 * \param paramsCount  [in]: Count of parameters
 *
 * \return Count of parameters limited to \ref Crsf::AppLayer::Params::paramsCountMax, 0 for null configuration
 */
static crsf_ParamCount_t Get_ParamsCount( crsf_ParamConfig_t * const paramsConfig,
                                          crsf_ParamCount_t paramsCount )
{
    crsf_ParamCount_t count = 0u;

    if( nullptr != paramsConfig )
    {
        if( Crsf::AppLayer::Params::paramsCountMax < paramsCount )
        {
            count = Crsf::AppLayer::Params::paramsCountMax;
        }
        else
        {
            count = paramsCount;
        }
    }
    else
    {
        count = 0u;
    }

    return ( count );
}

/* =============================== TASKS ==================================== */
