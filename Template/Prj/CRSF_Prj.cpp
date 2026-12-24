/**
 * \author Mr.Nobody
 * \file CRSF_Prj.cpp
 * \ingroup CRSF_Prj
 * \brief CRSF handler module - CRSF integration on flight controller side.
 *
 * Shows composition of the whole stack:
 * 1. Physical layer (USART over the Hal of the project, CRSF_Prj_Hal_Port.h).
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
#include "CRSF_Prj.h"                       /* Self include                   */
#include "CRSF_Prj_Port.h"                  /* Own port file include          */
#include "CRSF_Prj_Types.h"                 /* Module types definitions       */
#include "CRSF_Prj_PhyUsart.hpp"            /* USART physical layer           */
#include "Crsf_TL_Port.hpp"                 /* Transport layer                */
#include "Crsf_App_Port.hpp"                /* Application layer core         */
#include "Crsf_App_RcChannels_Port.hpp"     /* 0x16 RC channels               */
#include "Crsf_App_Telemetry_Port.hpp"      /* Telemetry RX / TX              */
#include "Crsf_App_Params_Port.hpp"         /* 0x28 - 0x2D parameters         */
#include "Crsf_App_Commands_Port.hpp"       /* 0x32 direct commands           */
/* ============================= TYPEDEFS =================================== */

/* ======================= FORWARD DECLARATIONS ============================= */

static crsf_RequestState_t CRSF_Prj_Get_RateGain  ( crsf_ParamValue_t *value );
static crsf_RequestState_t CRSF_Prj_Set_RateGain  ( crsf_ParamValue_t * const value );
static crsf_RequestState_t CRSF_Prj_Get_FlightMode( crsf_ParamValue_t *value );
static crsf_RequestState_t CRSF_Prj_Set_FlightMode( crsf_ParamValue_t * const value );
static crsf_RequestState_t CRSF_Prj_Get_Version   ( crsf_ParamValue_t *value );
static crsf_RequestState_t CRSF_Prj_Get_Calibrate ( crsf_ParamValue_t *value );
static crsf_RequestState_t CRSF_Prj_Set_Calibrate ( crsf_ParamValue_t * const value );
static crsf_CmdAction_t    CRSF_Prj_ForceDisarm   ( crsf_Command_t * const command );
static void                CRSF_Prj_LinkStatistics( crsf_LinkStatistics_t * const data );

/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Period of battery telemetry in ms */
static constexpr crsf_Time_t crsfApp_FastTelemetryPeriod = 100u;

/** Period of flight mode telemetry in ms */
static constexpr crsf_Time_t crsfApp_SlowTelemetryPeriod = 1000u;

/** Parameter number of the folder Tuning (configuration array index + 1) */
static constexpr crsf_ParamNumber_t crsfApp_ParamTuning = 1u;

/** Parameter number of the command Calibrate (configuration array index + 1) */
static constexpr crsf_ParamNumber_t crsfApp_ParamCalibrate = 5u;

/* ============================== MACROS ==================================== */

/** Count of items in array */
#define CRSF_PRJ_ITEMS_COUNT( array )        ( sizeof( array ) / sizeof( ( array )[ 0 ] ) )

/* ========================= EXPORTED VARIABLES ============================= */

/* ========================== LOCAL VARIABLES =============================== */

/* --------------------------- Application data ----------------------------- */

/** Rate gain, value with offset CRSF_PARAM_VALUE_OFFSET (1.00 - 2 decimal places) */
static crsf_ParamNumericValue_t crsfApp_RateGain = CRSF_PARAM_VALUE_OFFSET + 100u;

/** Index of the flight mode (option of the text selection parameter) */
static crsf_ParamNumericValue_t crsfApp_FlightMode = 0u;

/** Status of the calibration command */
static crsf_CmdStatus_t crsfApp_CalibStatus = CRSF_CMD_READY;

/** Battery telemetry (0 V, 0 A - signed values with offset 32768) */
static crsf_Battery_t crsfApp_Battery = { 0x8000u, 0x8000u, 0u, 0u };

/** Last received link statistics */
static crsf_LinkStatistics_t crsfApp_LinkStats = {};

/** Names of the flight modes (options of the text selection parameter) */
static const crsf_Text_t * const crsfApp_ModeNames[] = { "ACRO", "ANGLE", "HORIZON" };

/* ------------------------------ Configuration ----------------------------- */

/** Device information (0x29) */
static crsf_DeviceInfo_t       crsfApp_DeviceInfo =
{
    "EmBi FC",      /* Name             */
    0x00000001u,    /* SerialNumber     */
    0x00000001u,    /* HardwareId       */
    0x00010000u,    /* FirmwareId       */
    1u              /* ParameterVersion */
};

/** Parameters of the device (item 0 = parameter 1) */
static crsf_ParamConfig_t       crsfApp_Params[] =
{
    /* 1 */ CRSF_PARAM_FOLDER_ITEM        ( 0u, "Tuning" ),
    /* 2 */ CRSF_PARAM_FLOAT_ITEM         ( crsfApp_ParamTuning,
                                            "Rate gain",
                                            CRSF_Prj_Get_RateGain,
                                            CRSF_Prj_Set_RateGain,
                                            50u,
                                            300u,
                                            100u,
                                            2u,
                                            5u,
                                            "x" ),
    /* 3 */ CRSF_PARAM_TEXT_SELECTION_ITEM( crsfApp_ParamTuning,
                                            "Mode",
                                            "ACRO;ANGLE;HORIZON",
                                            CRSF_Prj_Get_FlightMode,
                                            CRSF_Prj_Set_FlightMode,
                                            0u,
                                            "" ),
    /* 4 */ CRSF_PARAM_INFO_ITEM          ( 0u, "Version", CRSF_Prj_Get_Version ),
    /* 5 */ CRSF_PARAM_COMMAND_ITEM       ( 0u, "Calibrate", CRSF_Prj_Get_Calibrate, CRSF_Prj_Set_Calibrate, 50u ),
};

/** Supported direct commands */
static const crsf_CommandConfig_t crsfApp_Commands[] =
{
    { CRSF_CMDID_FC, CRSF_SUBCMD_FC_FORCE_DISARM, CRSF_Prj_ForceDisarm },
};

/** Callbacks of received telemetry (assigned by \ref CRSF_Prj_Init) */
static crsf_TelemetryCallbacks_t crsfApp_TelemetryCallbacks = {};

/* ----------------------------- Stack objects ------------------------------ */

/** Physical layer (USART over the Hal of the project) */
static Crsf::UsartPhysicalLayer crsfApp_PhysicalLayer;

/** Transport layer */
static Crsf::TransportLayer crsfApp_TransportLayer( crsfApp_PhysicalLayer );

/** Handler of RC channels */
static Crsf::AppLayer::RcChannels crsfApp_RcChannels;

/** Handler of received telemetry */
static Crsf::AppLayer::TelemetryRx crsfApp_TelemetryRx( crsfApp_TelemetryCallbacks );

/** Handler of device parameters */
static Crsf::AppLayer::Params crsfApp_ParamsHandler( crsfApp_DeviceInfo,
                                                     crsfApp_Params,
                                                     CRSF_PRJ_ITEMS_COUNT( crsfApp_Params ) );

/** Handler of direct commands */
static Crsf::AppLayer::Commands crsfApp_CommandsHandler( crsfApp_Commands,
                                                         CRSF_PRJ_ITEMS_COUNT( crsfApp_Commands ) );

/** Handlers of received frames */
static Crsf::FrameHandler * const crsfApp_Handlers[] =
{
    &crsfApp_RcChannels,
    &crsfApp_TelemetryRx,
    &crsfApp_ParamsHandler,
    &crsfApp_CommandsHandler
};

/** Application core */
static Crsf::AppLayer::AppCore crsfApp_AppCore( crsfApp_TransportLayer,
                                                crsfApp_Handlers,
                                                CRSF_PRJ_ITEMS_COUNT( crsfApp_Handlers ) );

/** Transmitter of telemetry */
static Crsf::AppLayer::TelemetryTx crsfApp_TelemetryTx( crsfApp_AppCore );

/** Time counter of fast periodic telemetry in ms */
static crsf_Time_t crsfApp_FastTimer = 0u;

/** Time counter of slow periodic telemetry in ms */
static crsf_Time_t crsfApp_SlowTimer = 0u;

/* ======================== EXPORTED FUNCTIONS ============================== */

/** \brief Configures CRSF stack (call once before the first task) */
void CRSF_Prj_Init( void )
{
    crsfApp_TelemetryCallbacks.LinkStatistics = CRSF_Prj_LinkStatistics;

    crsfApp_AppCore.Set_DeviceAddr( CRSF_ADDR_FLIGHT_CONTROLLER );
    crsfApp_PhysicalLayer.Set_Baudrate( Crsf::PhysicalLayer::baudrateFullDuplex );
}


/**
 * \brief Cyclic task of the handler module, recommended period 1 ms
 *
 * \param taskTimeMs [in]: Period of task calling in ms
 */
void CRSF_Prj_Task( crsf_Time_t taskTimeMs )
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


/** \brief Returns state of RC link (CRSF_LINK_LOST = failsafe) */
crsf_LinkState_t CRSF_Prj_Get_LinkState( void )
{
    return ( crsfApp_RcChannels.Get_LinkState() );
}


/**
 * \brief Returns pulse width of a channel in us
 *
 * \param channelIndex [in]: Channel index 0 - 15
 */
crsf_PulseUs_t CRSF_Prj_Get_ChannelUs( crsf_ChannelIndex_t channelIndex )
{
    return ( crsfApp_RcChannels.Get_ChannelUs( channelIndex ) );
}


/**
 * \brief Updates battery telemetry
 *
 * \param voltageDv    [in]: Voltage in 0.1 V, offset 32768
 * \param currentDa    [in]: Current in 0.1 A, offset 32768
 * \param capacityMah  [in]: Used capacity in mAh
 * \param remainingPct [in]: Remaining capacity in %
 */
void CRSF_Prj_Set_Battery( crsf_Voltage_t voltageDv,
                          crsf_Current_t currentDa,
                          crsf_CapacityUsed_t capacityMah,
                          crsf_BatteryRemaining_t remainingPct )
{
    crsfApp_Battery.Voltage      = voltageDv;
    crsfApp_Battery.Current      = currentDa;
    crsfApp_Battery.CapacityUsed = capacityMah;
    crsfApp_Battery.Remaining    = remainingPct;
}

/* ========================== LOCAL FUNCTIONS =============================== */

/* ------------------------- Parameter callbacks ---------------------------- */

/** \brief Getter of the parameter Rate gain */
static crsf_RequestState_t CRSF_Prj_Get_RateGain( crsf_ParamValue_t *value )
{
    value->Number = crsfApp_RateGain;

    return ( CRSF_REQUEST_OK );
}


/** \brief Setter of the parameter Rate gain (range checked by the parameters handler) */
static crsf_RequestState_t CRSF_Prj_Set_RateGain( crsf_ParamValue_t * const value )
{
    crsfApp_RateGain = value->Number;

    return ( CRSF_REQUEST_OK );
}


/** \brief Getter of the parameter Mode */
static crsf_RequestState_t CRSF_Prj_Get_FlightMode( crsf_ParamValue_t *value )
{
    value->Number = CRSF_PARAM_VALUE_OFFSET + crsfApp_FlightMode;

    return ( CRSF_REQUEST_OK );
}


/** \brief Setter of the parameter Mode (index of the option is checked by the parameters handler) */
static crsf_RequestState_t CRSF_Prj_Set_FlightMode( crsf_ParamValue_t * const value )
{
    crsfApp_FlightMode = value->Number - CRSF_PARAM_VALUE_OFFSET;

    return ( CRSF_REQUEST_OK );
}


/** \brief Getter of the information Version */
static crsf_RequestState_t CRSF_Prj_Get_Version( crsf_ParamValue_t *value )
{
    value->Text = "1.0.0";

    return ( CRSF_REQUEST_OK );
}


/** \brief Getter of the command Calibrate - status and information text */
static crsf_RequestState_t CRSF_Prj_Get_Calibrate( crsf_ParamValue_t *value )
{
    value->Number = CRSF_PARAM_VALUE_OFFSET + crsfApp_CalibStatus;

    if( CRSF_CMD_PROGRESS == crsfApp_CalibStatus )
    {
        value->Text = "Keep still";
    }
    else
    {
        value->Text = "";
    }

    return ( CRSF_REQUEST_OK );
}


/** \brief Setter of the command Calibrate - start and cancel */
static crsf_RequestState_t CRSF_Prj_Set_Calibrate( crsf_ParamValue_t * const value )
{
    if( ( CRSF_PARAM_VALUE_OFFSET + CRSF_CMD_START ) == value->Number )
    {
        /* Calibration is started by application, it sets READY when finished
           and calls crsfApp_ParamsHandler.Request_EntryUpdate() */
        crsfApp_CalibStatus = CRSF_CMD_PROGRESS;
    }
    else if( ( CRSF_PARAM_VALUE_OFFSET + CRSF_CMD_CANCEL ) == value->Number )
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

/** \brief Direct command FC force disarm */
static crsf_CmdAction_t CRSF_Prj_ForceDisarm( crsf_Command_t * const command )
{
    (void)command;

    /* Application disarms motors here */
    return ( CRSF_CMD_ACTION_TAKEN );
}

/* ------------------------- Telemetry callbacks ---------------------------- */

/** \brief Received link statistics */
static void CRSF_Prj_LinkStatistics( crsf_LinkStatistics_t * const data )
{
    crsfApp_LinkStats = *data;
}

/* =============================== TASKS ==================================== */
