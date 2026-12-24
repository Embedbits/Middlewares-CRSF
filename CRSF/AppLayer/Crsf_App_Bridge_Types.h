/**
 * \defgroup Crsf_App_Bridge Crsf_App_Bridge
 * \ingroup Crsf
 * \brief CRSF bridge module - forwarding of frames between two CRSF ports
 */

/**
 * \author Mr.Nobody
 * \file Crsf_App_Bridge_Types.h
 * \ingroup Crsf_App_Bridge
 * \brief CRSF bridge module global types definition
 *
 * This file contains the types definitions used across the module and are
 * available for other modules through Port file.
 *
 */

#ifndef APPLAYER_CRSF_APP_BRIDGE_TYPES_H
#define APPLAYER_CRSF_APP_BRIDGE_TYPES_H
/* ============================== INCLUDES ================================== */
#include "Crsf_Types.h"                     /* Common types of CRSF modules   */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/* ========================== EXPORTED MACROS =============================== */

/* ============================== TYPEDEFS ================================== */

/** \brief Port of bridge */
typedef enum
{
    CRSF_BRIDGE_PORT_A = 0u, /**< First port         */
    CRSF_BRIDGE_PORT_B,      /**< Second port        */
    CRSF_BRIDGE_PORT_CNT     /**< Count of ports     */
}   crsf_BridgePort_t;


/** \brief Decision of bridge filter */
typedef enum
{
    CRSF_BRIDGE_DROP = 0u, /**< Frame is not forwarded */
    CRSF_BRIDGE_FORWARD    /**< Frame is forwarded     */
}   crsf_BridgeDecision_t;


/** \brief Bridge filter of application - decides if frame received on source port is forwarded */
typedef crsf_BridgeDecision_t ( crsf_BridgeFilter_t ) ( crsf_Frame_t * const frame, crsf_BridgePort_t sourcePort );


/** \brief Bridge statistics of one direction (frames received on the port) */
typedef struct
{
    crsf_Counter_t ForwardedCnt; /**< Frames forwarded to the other port                    */
    crsf_Counter_t FilteredCnt;  /**< Frames not forwarded (filter, addressed to own device) */
    crsf_Counter_t OverflowCnt;  /**< Frames lost - transmit queue of the other port full   */
}   crsf_BridgeStats_t;


/** \brief Index of physical port of bridge */
typedef uint8_t crsf_PortIndex_t;

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */


#endif /* APPLAYER_CRSF_APP_BRIDGE_TYPES_H */
