/**
 * \defgroup Crsf_TL Crsf_TL
 * \ingroup Crsf
 * \brief CRSF Transport Layer (TL) module
 */

/**
 * \author Mr.Nobody
 * \file Crsf_TL_Types.h
 * \ingroup Crsf_TL
 * \brief CRSF Transport Layer (TL) module global types definition
 *
 * This file contains the types definitions used across the module and are
 * available for other modules through Port file.
 *
 */

#ifndef TRANSPORTLAYER_CRSF_TL_TYPES_H
#define TRANSPORTLAYER_CRSF_TL_TYPES_H
/* ============================== INCLUDES ================================== */
#include "Crsf_Types.h"                     /* Common types of CRSF modules   */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/* ========================== EXPORTED MACROS =============================== */

/* ============================== TYPEDEFS ================================== */

/** \brief Actual state of transport layer */
typedef enum
{
    CRSF_TL_INIT = 0u, /**< Physical layer not initialized yet */
    CRSF_TL_ACTIVE     /**< Transport layer is running         */
}   crsf_TransportLayerState_t;


/** \brief Accepted sync bytes of received frames */
typedef enum
{
    CRSF_SYNC_STANDARD = 0u, /**< Serial sync byte, broadcast address and own device address         */
    CRSF_SYNC_ANY,           /**< Any byte (transparent bridge) - frame is checked by length and CRC */
    CRSF_SYNC_NO_BROADCAST   /**< Serial sync byte and own device address (receiver port)            */
}   crsf_SyncMode_t;


/** \brief Index or count of transmit queue entries */
typedef uint8_t crsf_TxQueueIndex_t;


/** \brief Communication statistics counters of the transport layer */
typedef struct
{
    crsf_Counter_t FramesRcvdCnt;    /**< Count of received valid frames                           */
    crsf_Counter_t CrcErrorCnt;      /**< Count of frames with invalid CRC                         */
    crsf_Counter_t LengthErrorCnt;   /**< Count of invalid frame length fields                     */
    crsf_Counter_t DiscardedByteCnt; /**< Count of bytes discarded while searching for sync byte   */
    crsf_Counter_t FramesSentCnt;    /**< Count of transmitted frames                              */
    crsf_Counter_t TxOverflowCnt;    /**< Count of frames rejected because transmit queue was full */
}   crsf_StatsCounter_t;

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */


#endif /* TRANSPORTLAYER_CRSF_TL_TYPES_H */
