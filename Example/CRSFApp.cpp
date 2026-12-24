/**
 * \author Mr.Nobody
 * \file CRSFApp.cpp
 * \ingroup CRSFApp
 * \brief Example of CRSF integration on flight controller side.
 *
 * Shows composition of the whole stack:
 * 1. Physical layer (USART over CRSFApp_Hal.h, implemented by application).
 * 2. Transport layer (frame search, CRC, transmit queue).
 * 3. Frame handlers - RC channels with failsafe, link statistics, device
 *    parameters (configurable from the remote control menu) and direct
 *    commands.
 * 4. Application core dispatching received frames to handlers.
 * 5. Periodic telemetry sent by TelemetryTx.
 *
 * All objects are static, no dynamic memory is used.
 */

/* ============================= INCLUDES =================================== */
#include "CRSFApp_Port.h"                   /* Self include                   */
#include "CRSFApp_PhyUsart.hpp"             /* USART physical layer           */
#include "Crsf_TL.hpp"                      /* Transport layer                */
#include "Crsf_App.hpp"                     /* Application layer core         */
#include "Crsf_App_RcChannels.hpp"          /* 0x16 RC channels               */
#include "Crsf_App_Telemetry.hpp"           /* Telemetry RX / TX              */
#include "Crsf_App_Params.hpp"              /* 0x28 - 0x2D parameters         */
#include "Crsf_App_Commands.hpp"            /* 0x32 direct commands           */
/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Period of battery and attitude telemetry in ms */
static constexpr crsf_Time_t crsfApp_FastTelemetryPeriod = 100u;

/** Period of flight mode telemetry in ms */
static constexpr crsf_Time_t crsfApp_SlowTelemetryPeriod = 1000u;

/** Parameter numbers (configuration array index + 1) */
static constexpr crsf_ParamNumber_t crsfApp_ParamTuning    = 1u;
static constexpr crsf_ParamNumber_t crsfApp_ParamCalibrate = 5u;

/** Count of items in array */
#define CRSFAPP_ITEMS_COUNT( array )        ( sizeof( array ) / sizeof( ( array )[ 0 ] ) )

/* ========================== LOCAL VARIABLES =============================== */

/* --------------------------- Application data ----------------------------- */

static int32_t           crsfApp_RateGain   = 100;    /* 1.00 */
static int32_t           crsfApp_FlightMode = 0;
static crsf_CmdStatus_t  crsfApp_CalibStatus = CRSF_CMD_READY;
static crsf_Battery_t    crsfApp_Battery    = { 0, 0, 0u, 0u };
static crsf_LinkStatistics_t crsfApp_LinkStats = {};

static const char * const crsfApp_ModeNames[] = { "ACRO", "ANGLE", "HORIZON" };

/* ------------------------- Parameter callbacks ---------------------------- */

static crsf_RequestState_t CRSFApp_Get_RateGain( crsf_ParamValue_t *value )
{
    value->Number = crsfApp_RateGain;
    return ( CRSF_REQUEST_OK );
}

static crsf_RequestState_t CRSFApp_Set_RateGain( const crsf_ParamValue_t *value )
{
    crsfApp_RateGain = value->Number;
    return ( CRSF_REQUEST_OK );
}

static crsf_RequestState_t CRSFApp_Get_FlightMode( crsf_ParamValue_t *value )
{
    value->Number = crsfApp_FlightMode;
    return ( CRSF_REQUEST_OK );
}

static crsf_RequestState_t CRSFApp_Set_FlightMode( const crsf_ParamValue_t *value )
{
    crsfApp_FlightMode = value->Number;
    return ( CRSF_REQUEST_OK );
}

static crsf_RequestState_t CRSFApp_Get_Version( crsf_ParamValue_t *value )
{
    value->Text = "1.0.0";
    return ( CRSF_REQUEST_OK );
}

static crsf_RequestState_t CRSFApp_Get_Calibrate( crsf_ParamValue_t *value )
{
    value->Number = crsfApp_CalibStatus;
    value->Text   = ( CRSF_CMD_PROGRESS == crsfApp_CalibStatus ) ? "Keep still" : "";
    return ( CRSF_REQUEST_OK );
}

static crsf_RequestState_t CRSFApp_Set_Calibrate( const crsf_ParamValue_t *value )
{
    if( CRSF_CMD_START == value->Number )
    {
        /* Calibration is started by application, it sets READY when finished
           and calls crsfApp_Params.Request_EntryUpdate() */
        crsfApp_CalibStatus = CRSF_CMD_PROGRESS;
    }
    else if( CRSF_CMD_CANCEL == value->Number )
    {
        crsfApp_CalibStatus = CRSF_CMD_READY;
    }
    else
    {
        /* Confirmation not used by this command */
    }

    return ( CRSF_REQUEST_OK );
}

/* -------------------------- Command callbacks ----------------------------- */

static crsf_CmdAction_t CRSFApp_ForceDisarm( const crsf_Command_t *command )
{
    (void)command;

    /* Application disarms motors here */
    return ( CRSF_CMD_ACTION_TAKEN );
}

/* ------------------------- Telemetry callbacks ---------------------------- */

static void CRSFApp_LinkStatistics( const crsf_LinkStatistics_t *data )
{
    crsfApp_LinkStats = *data;
}

/* ------------------------------ Configuration ----------------------------- */

static const crsf_DeviceInfo_t crsfApp_DeviceInfo =
{
    "EmBi FC",      /* Name             */
    0x00000001u,    /* SerialNumber     */
    0x00000001u,    /* HardwareId       */
    0x00010000u,    /* FirmwareId       */
    1u              /* ParameterVersion */
};

static const crsf_ParamConfig_t crsfApp_Params[] =
{
    /* 1 */ CRSF_PARAM_FOLDER_ITEM        ( 0u, "Tuning" ),
    /* 2 */ CRSF_PARAM_FLOAT_ITEM         ( crsfApp_ParamTuning, "Rate gain", CRSFApp_Get_RateGain, CRSFApp_Set_RateGain,
                                            50, 300, 100, 2u, 5, "x" ),
    /* 3 */ CRSF_PARAM_TEXT_SELECTION_ITEM( crsfApp_ParamTuning, "Mode", "ACRO;ANGLE;HORIZON",
                                            CRSFApp_Get_FlightMode, CRSFApp_Set_FlightMode, 0, "" ),
    /* 4 */ CRSF_PARAM_INFO_ITEM          ( 0u, "Version", CRSFApp_Get_Version ),
    /* 5 */ CRSF_PARAM_COMMAND_ITEM       ( 0u, "Calibrate", CRSFApp_Get_Calibrate, CRSFApp_Set_Calibrate, 50 ),
};

static const crsf_CommandConfig_t crsfApp_Commands[] =
{
    { CRSF_CMDID_FC, CRSF_SUBCMD_FC_FORCE_DISARM, CRSFApp_ForceDisarm },
};

static crsf_TelemetryCallbacks_t crsfApp_TelemetryCallbacks = {};

/* ----------------------------- Stack objects ------------------------------ */

static Crsf::UsartPhysicalLayer       crsfApp_PhysicalLayer;

static Crsf::TransportLayer           crsfApp_TransportLayer( crsfApp_PhysicalLayer );

static Crsf::AppLayer::RcChannels     crsfApp_RcChannels;
static Crsf::AppLayer::TelemetryRx    crsfApp_TelemetryRx( crsfApp_TelemetryCallbacks );
static Crsf::AppLayer::Params         crsfApp_ParamsHandler( crsfApp_DeviceInfo, crsfApp_Params,
                                                                 CRSFAPP_ITEMS_COUNT( crsfApp_Params ) );
static Crsf::AppLayer::Commands       crsfApp_CommandsHandler( crsfApp_Commands,
                                                                   CRSFAPP_ITEMS_COUNT( crsfApp_Commands ) );

static Crsf::FrameHandler * const     crsfApp_Handlers[] =
{
    &crsfApp_RcChannels, &crsfApp_TelemetryRx, &crsfApp_ParamsHandler, &crsfApp_CommandsHandler
};

static Crsf::AppLayer::AppCore        crsfApp_AppCore( crsfApp_TransportLayer, crsfApp_Handlers,
                                                           CRSFAPP_ITEMS_COUNT( crsfApp_Handlers ) );

static Crsf::AppLayer::TelemetryTx    crsfApp_TelemetryTx( crsfApp_AppCore );

/** Time counters of periodic telemetry */
static crsf_Time_t crsfApp_FastTimer = 0u;
static crsf_Time_t crsfApp_SlowTimer = 0u;

/* ======================== EXPORTED FUNCTIONS ============================== */

void CRSFApp_Init( void )
{
    crsfApp_TelemetryCallbacks.LinkStatistics = CRSFApp_LinkStatistics;

    crsfApp_AppCore.Set_DeviceAddr( CRSF_ADDR_FLIGHT_CONTROLLER );
    crsfApp_PhysicalLayer.Set_Baudrate( Crsf::PhysicalLayer::baudrateFullDuplex );
}


void CRSFApp_Task( crsf_Time_t taskTimeMs )
{
    crsfApp_AppCore.Task( taskTimeMs );

    crsfApp_FastTimer += taskTimeMs;
    crsfApp_SlowTimer += taskTimeMs;

    if( crsfApp_FastTelemetryPeriod <= crsfApp_FastTimer )
    {
        crsfApp_FastTimer = 0u;

        (void)crsfApp_TelemetryTx.Send_Battery( crsfApp_Battery );
    }
    else
    {
        /* Not yet */
    }

    if( crsfApp_SlowTelemetryPeriod <= crsfApp_SlowTimer )
    {
        crsfApp_SlowTimer = 0u;

        (void)crsfApp_TelemetryTx.Send_FlightMode( crsfApp_ModeNames[ crsfApp_FlightMode ] );

        /* Report end of calibration started from remote control menu */
        if( CRSF_CMD_PROGRESS == crsfApp_CalibStatus )
        {
            crsfApp_CalibStatus = CRSF_CMD_READY;
            (void)crsfApp_ParamsHandler.Request_EntryUpdate( crsfApp_ParamCalibrate, CRSF_ADDR_REMOTE_CONTROL );
        }
        else
        {
            /* Calibration not running */
        }
    }
    else
    {
        /* Not yet */
    }
}


crsf_LinkState_t CRSFApp_Get_LinkState( void )
{
    return ( crsfApp_RcChannels.Get_LinkState() );
}


int32_t CRSFApp_Get_ChannelUs( uint8_t channelIndex )
{
    return ( crsfApp_RcChannels.Get_ChannelUs( channelIndex ) );
}


void CRSFApp_Set_Battery( int16_t voltageDv, int16_t currentDa, uint32_t capacityMah, uint8_t remainingPct )
{
    crsfApp_Battery.Voltage      = voltageDv;
    crsfApp_Battery.Current      = currentDa;
    crsfApp_Battery.CapacityUsed = capacityMah;
    crsfApp_Battery.Remaining    = remainingPct;
}
