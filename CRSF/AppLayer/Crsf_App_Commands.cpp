/**
 * \author Mr.Nobody
 * \file Crsf_App_Commands.cpp
 * \ingroup Crsf_App_Commands
 * \brief CRSF 0x32 Direct commands - reception and Command ACK.
 */

/* ============================= INCLUDES =================================== */
#include "Crsf_App_Commands.hpp"            /* Self include                   */
#include "Crsf_App_Commands_Port.hpp"       /* Own port file include          */
#include "Crsf_App_Commands_Types.h"        /* Module types definitions       */
#include "Crsf_App_Codec_Port.hpp"          /* Payload writer                 */
#include "Crsf_Crc_Port.hpp"                /* Command CRC                    */
/* ============================= TYPEDEFS =================================== */

/* ======================= FORWARD DECLARATIONS ============================= */
static crsf_CommandCount_t Get_CommandsCount( const crsf_CommandConfig_t commandsConfig[],
                                              crsf_CommandCount_t commandsCount );

/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Position of command ID in payload */
static constexpr crsf_MsgLength_t crsf_CommandIdPos = 0u;

/** Position of sub-command ID in payload */
static constexpr crsf_MsgLength_t crsf_SubCommandIdPos = 1u;

/** Position of command data in payload */
static constexpr crsf_MsgLength_t crsf_CommandDataPos = 2u;

/** Length of command CRC */
static constexpr crsf_MsgLength_t crsf_CommandCrcLen = 1u;

/** Minimal payload length - command ID, sub-command ID and command CRC */
static constexpr crsf_MsgLength_t crsf_CommandMinLen = crsf_CommandDataPos + crsf_CommandCrcLen;

/* ============================== MACROS ==================================== */

/* ========================= EXPORTED VARIABLES ============================= */

/* ========================== LOCAL VARIABLES =============================== */

/* ======================== EXPORTED FUNCTIONS ============================== */

/**
 * \brief Constructor of direct commands receiver
 *
 * \param commandsConfig [in]: Supported commands (can be null if count is 0)
 * \param commandsCount  [in]: Count of supported commands
 * \param ackEnabled     [in]: Commands addressed to own device are acknowledged
 */
Crsf::AppLayer::Commands::Commands( const crsf_CommandConfig_t commandsConfig[],
                                    crsf_CommandCount_t commandsCount,
                                    crsf_FunctionState_t ackEnabled ) :
    commands( commandsConfig ),
    commandsCnt( Get_CommandsCount( commandsConfig, commandsCount ) ),
    ackActive( ackEnabled )
{
}


/** \brief Handler processes only \ref CRSF_FRAMETYPE_COMMAND */
crsf_FrameTypeStatus_t Crsf::AppLayer::Commands::Get_FrameTypeStatus( crsf_FrameType_t frameType ) const
{
    crsf_FrameTypeStatus_t status = CRSF_FRAMETYPE_NOT_SUPPORTED;

    if( CRSF_FRAMETYPE_COMMAND == frameType )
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
 * \brief Checks command CRC, executes command and sends ACK
 *
 * \param frame  [in]: Received frame
 * \param sender [in]: Interface used for ACK
 */
void Crsf::AppLayer::Commands::Process_Frame( crsf_Frame_t &frame, FrameSender &sender )
{
    if( crsf_CommandMinLen <= frame.PayloadLen )
    {
        crsf_RawByte_t         header[]   = { static_cast<crsf_RawByte_t>( frame.Type ),
                                              static_cast<crsf_RawByte_t>( frame.DestAddr ),
                                              static_cast<crsf_RawByte_t>( frame.OrigAddr ) };
        const crsf_MsgLength_t dataLength = frame.PayloadLen - crsf_CommandCrcLen;

        crsf_Crc8_t commandCrc = Crc8::commandCrc.Get_Crc( header, sizeof( header ) );
        commandCrc             = Crc8::commandCrc.Update_Crc( commandCrc, frame.Payload, dataLength );

        if( commandCrc == frame.Payload[ dataLength ] )
        {
            crsf_Command_t       command =
            {
                frame.OrigAddr,
                frame.DestAddr,
                static_cast<crsf_CmdId_t>( frame.Payload[ crsf_CommandIdPos ] ),
                static_cast<crsf_SubCmdId_t>( frame.Payload[ crsf_SubCommandIdPos ] ),
                &frame.Payload[ crsf_CommandDataPos ],
                static_cast<crsf_MsgLength_t>( dataLength - crsf_CommandDataPos )
            };

            crsf_CmdAction_t action = CRSF_CMD_ACTION_NONE;

            for( crsf_CommandIndex_t commandIndex = 0u; commandsCnt > commandIndex; commandIndex++ )
            {
                if( ( commands[ commandIndex ].CommandId    == command.CommandId                 ) &&
                    ( commands[ commandIndex ].SubCommandId == command.SubCommandId              ) &&
                    ( nullptr                               != commands[ commandIndex ].Callback )    )
                {
                    action = commands[ commandIndex ].Callback( &command );
                }
                else
                {
                    /* Other command */
                }
            }

            /* Own address read after the callbacks (a callback can change it) */
            const crsf_DeviceAddr_t ownAddr = sender.Get_DeviceAddr();

            if( ( CRSF_FUNCTION_ACTIVE == ackActive         ) &&
                ( CRSF_CMDID_ACK       != command.CommandId ) &&
                ( ownAddr              == frame.DestAddr    )    )
            {
                Send_Ack( command, action, sender );
            }
            else
            {
                /* ACK not requested */
            }
        }
        else
        {
            crcErrorCnt++;
        }
    }
    else
    {
        /* Frame too short */
    }
}


/** \brief Returns count of commands with invalid command CRC */
crsf_Counter_t Crsf::AppLayer::Commands::Get_CrcErrorCnt( void ) const
{
    return ( crcErrorCnt );
}

/* ========================== LOCAL FUNCTIONS =============================== */

/**
 * \brief Sends Command ACK to origin of command
 *
 * \param command [in]: Acknowledged command
 * \param action  [in]: Result of execution
 * \param sender  [in]: Interface used for sending
 */
void Crsf::AppLayer::Commands::Send_Ack( crsf_Command_t &command, crsf_CmdAction_t action, FrameSender &sender )
{
    crsf_RawByte_t       header[] = { static_cast<crsf_RawByte_t>( CRSF_FRAMETYPE_COMMAND ),
                                      static_cast<crsf_RawByte_t>( command.OrigAddr ),
                                      static_cast<crsf_RawByte_t>( sender.Get_DeviceAddr() ) };

    crsf_RawByte_t payload[ CRSF_EXT_PAYLOAD_MAX_LEN ] = { 0u };
    PayloadWriter  writer( payload, CRSF_EXT_PAYLOAD_MAX_LEN );

    writer.Put_U8    ( CRSF_CMDID_ACK );
    writer.Put_U8    ( command.CommandId );
    writer.Put_U8    ( command.SubCommandId );
    writer.Put_U8    ( static_cast<crsf_RawByte_t>( action ) );
    writer.Put_String( nullptr );

    crsf_Crc8_t commandCrc = Crc8::commandCrc.Get_Crc( header, sizeof( header ) );
    commandCrc             = Crc8::commandCrc.Update_Crc( commandCrc, payload, writer.Get_Length() );

    writer.Put_U8( commandCrc );

    (void)sender.Send_ExtFrame( CRSF_FRAMETYPE_COMMAND, command.OrigAddr, payload, writer.Get_Length() );
}


/**
 * \brief Returns count of configured commands
 *
 * \param commandsConfig [in]: Supported commands (can be null)
 * \param commandsCount  [in]: Count of supported commands
 *
 * \return Count of commands, 0 for null configuration
 */
static crsf_CommandCount_t Get_CommandsCount( const crsf_CommandConfig_t commandsConfig[],
                                              crsf_CommandCount_t commandsCount )
{
    crsf_CommandCount_t count = 0u;

    if( nullptr != commandsConfig )
    {
        count = commandsCount;
    }
    else
    {
        count = 0u;
    }

    return ( count );
}

/* =============================== TASKS ==================================== */
