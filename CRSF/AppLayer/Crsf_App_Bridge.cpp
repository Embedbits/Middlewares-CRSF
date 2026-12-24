/**
 * \author Mr.Nobody
 * \file Crsf_App_Bridge.cpp
 * \ingroup Crsf_App_Bridge
 * \brief CRSF bridge - forwarding of frames between two CRSF ports.
 */

/* ============================= INCLUDES =================================== */
#include "Crsf_App_Bridge.hpp"              /* Self include                   */
#include "Crsf_App_Bridge_Port.hpp"         /* Own port file include          */
#include "Crsf_App_Bridge_Types.h"          /* Module types definitions       */
/* ============================= TYPEDEFS =================================== */

/* ======================= FORWARD DECLARATIONS ============================= */

/* ========================= SYMBOLIC CONSTANTS ============================= */

/* ============================== MACROS ==================================== */

/* ========================= EXPORTED VARIABLES ============================= */

/* ========================== LOCAL VARIABLES =============================== */

/* ======================== EXPORTED FUNCTIONS ============================== */

/**
 * \brief Constructor of bridge
 *
 * \param portA [in]: Transport layer of port A
 * \param portB [in]: Transport layer of port B
 */
Crsf::AppLayer::Bridge::Bridge( TransportLayer &portA, TransportLayer &portB ) :
    ports{ &portA, &portB },
    observers{ { *this, CRSF_BRIDGE_PORT_A }, { *this, CRSF_BRIDGE_PORT_B } }
{
}


/**
 * \brief Cyclic task of standalone bridge
 *
 * Runs tasks of both transport layers and forwards received frames (at most
 * \ref framesPerTaskMax per port). Not used when ports have application cores.
 *
 * \param taskTime [in]: Period of task calling in ms [0.001s]
 */
void Crsf::AppLayer::Bridge::Task( crsf_Time_t taskTime )
{
    for( crsf_PortIndex_t portIndex = 0u; CRSF_BRIDGE_PORT_CNT > portIndex; portIndex++ )
    {
        ports[ portIndex ]->Task( taskTime );
    }

    for( crsf_PortIndex_t portIndex = 0u; CRSF_BRIDGE_PORT_CNT > portIndex; portIndex++ )
    {
        crsf_Frame_t     frame   = {};
        crsf_FlagState_t reading = CRSF_FLAG_ACTIVE;

        for( crsf_FrameCount_t framesCount = 0u;
             ( framesPerTaskMax > framesCount ) &&
             ( CRSF_FLAG_ACTIVE == reading    );
             framesCount++ )
        {
            const crsf_RequestState_t frameState = ports[ portIndex ]->Get_Frame( frame );

            if( CRSF_REQUEST_OK == frameState )
            {
                Forward_Frame( frame, static_cast<crsf_BridgePort_t>( portIndex ) );
            }
            else
            {
                /* No other complete frame received on the port */
                reading = CRSF_FLAG_INACTIVE;
            }
        }
    }
}


/**
 * \brief Returns observer of port, to be attached to application core of the port
 *
 * \param port [in]: Port (invalid value returns observer of port A)
 *
 * \return Observer forwarding frames received on the port to the other port
 */
Crsf::FrameObserver &Crsf::AppLayer::Bridge::Get_PortObserver( crsf_BridgePort_t port )
{
    crsf_BridgePort_t observerPort = CRSF_BRIDGE_PORT_A;

    if( CRSF_BRIDGE_PORT_B == port )
    {
        observerPort = CRSF_BRIDGE_PORT_B;
    }
    else
    {
        observerPort = CRSF_BRIDGE_PORT_A;
    }

    return ( observers[ observerPort ] );
}


/**
 * \brief Sets application filter called for every frame before forwarding
 *
 * \param filter [in]: Filter (null forwards all frames)
 */
void Crsf::AppLayer::Bridge::Set_Filter( crsf_BridgeFilter_t *filter )
{
    bridgeFilter = filter;
}


/**
 * \brief Enables skipping of extended frames addressed to own device
 *
 * Own address is the device address of transport layer of the source port.
 * Broadcast frames are always forwarded.
 *
 * \param skipOwnFrames [in]: \ref CRSF_FUNCTION_ACTIVE - frames for own device are not forwarded
 */
void Crsf::AppLayer::Bridge::Set_SkipOwnFrames( crsf_FunctionState_t skipOwnFrames )
{
    skipOwn = skipOwnFrames;
}


/**
 * \brief Returns statistics of frames received on port
 *
 * \param sourcePort [in]: Port
 *
 * \return Statistics (zeros for invalid port)
 */
crsf_BridgeStats_t Crsf::AppLayer::Bridge::Get_Stats( crsf_BridgePort_t sourcePort ) const
{
    crsf_BridgeStats_t portStats = { 0u, 0u, 0u };

    if( CRSF_BRIDGE_PORT_CNT > sourcePort )
    {
        portStats = stats[ sourcePort ];
    }
    else
    {
        /* Invalid port */
    }

    return ( portStats );
}


/** \brief Resets statistics of both ports */
void Crsf::AppLayer::Bridge::Reset_Stats( void )
{
    for( crsf_PortIndex_t portIndex = 0u; CRSF_BRIDGE_PORT_CNT > portIndex; portIndex++ )
    {
        stats[ portIndex ] = { 0u, 0u, 0u };
    }
}

/* ========================== LOCAL FUNCTIONS =============================== */

/** \brief Constructor of port observer */
Crsf::AppLayer::Bridge::PortObserver::PortObserver( Bridge &bridgeObj, crsf_BridgePort_t sourcePort ) :
    bridge( bridgeObj ),
    port( sourcePort )
{
}


/** \brief Forwards frame received on observed port */
void Crsf::AppLayer::Bridge::PortObserver::Observe_Frame( crsf_Frame_t &frame )
{
    bridge.Forward_Frame( frame, port );
}


/**
 * \brief Forwards frame to the other port if it passes filters
 *
 * \param frame      [in]: Received frame
 * \param sourcePort [in]: Port the frame was received on
 */
void Crsf::AppLayer::Bridge::Forward_Frame( crsf_Frame_t &frame, crsf_BridgePort_t sourcePort )
{
    crsf_BridgePort_t destPort = CRSF_BRIDGE_PORT_A;

    if( CRSF_BRIDGE_PORT_A == sourcePort )
    {
        destPort = CRSF_BRIDGE_PORT_B;
    }
    else
    {
        destPort = CRSF_BRIDGE_PORT_A;
    }

    crsf_BridgeStats_t     &portStats = stats[ sourcePort ];
    const crsf_DeviceAddr_t ownAddr   = ports[ sourcePort ]->Get_DeviceAddr();
    crsf_FlagState_t        forward   = CRSF_FLAG_ACTIVE;

    if( ( CRSF_FUNCTION_ACTIVE == skipOwn          ) &&
        ( CRSF_HEADER_EXTENDED == frame.HeaderType ) &&
        ( ownAddr              == frame.DestAddr   )    )
    {
        /* Extended frame addressed to own device */
        forward = CRSF_FLAG_INACTIVE;
    }
    else if( nullptr != bridgeFilter )
    {
        const crsf_BridgeDecision_t decision = bridgeFilter( &frame, sourcePort );

        if( CRSF_BRIDGE_DROP == decision )
        {
            forward = CRSF_FLAG_INACTIVE;
        }
        else
        {
            /* Frame passed the application filter */
        }
    }
    else
    {
        /* No application filter */
    }

    if( CRSF_FLAG_INACTIVE == forward )
    {
        portStats.FilteredCnt++;
    }
    else
    {
        const crsf_RequestState_t sendState = ports[ destPort ]->Send_RawFrame( frame.Raw, frame.RawLen );

        if( CRSF_REQUEST_OK == sendState )
        {
            portStats.ForwardedCnt++;
        }
        else
        {
            portStats.OverflowCnt++;
        }
    }
}

/* =============================== TASKS ==================================== */
