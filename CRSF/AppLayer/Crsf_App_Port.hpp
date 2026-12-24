/**
 * \author Mr.Nobody
 * \file Crsf_App_Port.hpp
 * \ingroup Crsf_App
 * \brief CRSF application layer core module public functionality
 *
 * - \ref Crsf::FrameSender  - interface used by handlers to send frames
 *   (implemented by \ref Crsf::AppLayer::AppCore).
 * - \ref Crsf::FrameObserver - observer of all received frames.
 * - \ref Crsf::FrameHandler - base class of received frames handlers.
 * - \ref Crsf::AppLayer::AppCore - application layer core.
 *
 */

#ifndef APPLAYER_CRSF_APP_PORT_HPP
#define APPLAYER_CRSF_APP_PORT_HPP

/* ============================= INCLUDES =================================== */
#include "Crsf_App_Types.h"                 /* Module types definition        */
#include "Crsf_TL_Port.hpp"                 /* Transport layer                */
/* ============================= TYPEDEFS =================================== */

/* ========================= SYMBOLIC CONSTANTS ============================= */

/* ========================= EXPORTED MACROS ================================ */

/* ========================= EXPORTED VARIABLES ============================= */

/* ======================== EXPORTED FUNCTIONS ============================== */

namespace Crsf
{
    /**
     * \brief Interface used by handlers to send frames
     *
     * Implemented by \ref Crsf::AppLayer::AppCore over transport layer.
     */
    class FrameSender
    {
    public:
        virtual ~FrameSender() = default;

        /** \brief Sends frame with short header */
        virtual crsf_RequestState_t Send_Frame   ( crsf_FrameType_t frameType,
                                                   crsf_RawByte_t * const payload,
                                                   crsf_MsgLength_t payloadLen ) = 0;

        /** \brief Sends frame with extended header, origin is own device address */
        virtual crsf_RequestState_t Send_ExtFrame( crsf_FrameType_t frameType,
                                                   crsf_DeviceAddr_t destAddr,
                                                   crsf_RawByte_t * const payload,
                                                   crsf_MsgLength_t payloadLen ) = 0;

        /** \brief Returns own device address */
        virtual crsf_DeviceAddr_t   Get_DeviceAddr( void ) const = 0;
    };


    /**
     * \brief Observer of all received valid frames
     *
     * Called by \ref Crsf::AppLayer::AppCore for every received frame before
     * it is dispatched to handlers, also for frames addressed to other devices
     * (eg. \ref Crsf::AppLayer::Bridge).
     */
    class FrameObserver
    {
    public:
        virtual ~FrameObserver() = default;

        /** \brief Processes received frame (pointers valid only during the call) */
        virtual void Observe_Frame( crsf_Frame_t &frame ) = 0;
    };


    /**
     * \brief Base class of received frames handlers
     *
     * Application core passes every received frame (extended frames only if
     * addressed to own device or broadcast) to all handlers supporting its
     * type.
     */
    class FrameHandler
    {
    public:
        virtual ~FrameHandler() = default;

        /** \brief Returns \ref CRSF_FRAMETYPE_SUPPORTED if handler processes frame type */
        virtual crsf_FrameTypeStatus_t Get_FrameTypeStatus( crsf_FrameType_t frameType ) const = 0;

        /**
         * \brief Processes received frame
         *
         * \param frame  [in]: Received frame
         * \param sender [in]: Interface used for response
         */
        virtual void Process_Frame( crsf_Frame_t &frame, FrameSender &sender ) = 0;

        /**
         * \brief Cyclic task of handler (called by application core)
         *
         * \param taskTime [in]: Period of task calling in ms [0.001s]
         * \param sender   [in]: Interface used for sending
         */
        virtual void Task( crsf_Time_t taskTime, FrameSender &sender )
        {
            (void)taskTime;
            (void)sender;
        }
    };

    namespace AppLayer
    {
        /**
         * \brief Application layer core
         *
         * - Reads received frames from transport layer and passes them to all
         *   handlers supporting the frame type.
         * - Extended frames are passed to handlers only if they are addressed to
         *   own device or broadcast.
         * - Optional frame callback and frame observer are called for every
         *   received frame (eg. \ref Crsf::AppLayer::Bridge forwarding frames to
         *   other CRSF port).
         * - Provides \ref Crsf::FrameSender interface to handlers and application
         *   (origin of extended frames is own device address).
         */
        class AppCore : public FrameSender
        {
        public:
            AppCore( TransportLayer &transportLayerObj,
                     FrameHandler * const frameHandlers[],
                     crsf_HandlerCount_t handlersCount );

            void Task( crsf_Time_t taskTime );

            crsf_RequestState_t Send_Frame   ( crsf_FrameType_t frameType,
                                               crsf_RawByte_t * const payload,
                                               crsf_MsgLength_t payloadLen ) override;
            crsf_RequestState_t Send_ExtFrame( crsf_FrameType_t frameType,
                                               crsf_DeviceAddr_t destAddr,
                                               crsf_RawByte_t * const payload,
                                               crsf_MsgLength_t payloadLen ) override;
            crsf_DeviceAddr_t   Get_DeviceAddr( void ) const override;

            void Set_DeviceAddr( crsf_DeviceAddr_t deviceAddr );

            void Set_FrameCallback( crsf_FrameCallback_t *callback );
            void Set_FrameObserver( FrameObserver *observer );

            /** Maximal count of frames processed in one task (other frames wait for next task) */
            static constexpr crsf_FrameCount_t framesPerTaskMax = 8u;

        private:

            void Dispatch_Frame( crsf_Frame_t &frame );

            /** Transport layer object reference */
            TransportLayer &transportLayer;

            /** Pointer to array of frame handlers */
            FrameHandler * const *handlers;

            /** Count of frame handlers */
            crsf_HandlerCount_t handlersCnt = 0u;

            /** Callback of all received frames (optional) */
            crsf_FrameCallback_t *frameCallback = nullptr;

            /** Observer of all received frames (optional) */
            FrameObserver *frameObserver = nullptr;
        };
    } /* namespace AppLayer */
} /* namespace Crsf */

#endif /* APPLAYER_CRSF_APP_PORT_HPP */
