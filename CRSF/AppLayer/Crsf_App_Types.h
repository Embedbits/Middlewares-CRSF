/**
 * \defgroup Crsf_App Crsf_App
 * \ingroup Crsf
 * \brief CRSF application layer core module
 */

/**
 * \author Mr.Nobody
 * \file Crsf_App_Types.h
 * \ingroup Crsf_App
 * \brief CRSF application layer core module global types definition
 *
 * This file contains the types definitions used across the module and are
 * available for other modules through Port file.
 *
 */

#ifndef APPLAYER_CRSF_APP_TYPES_H
#define APPLAYER_CRSF_APP_TYPES_H
/* ============================== INCLUDES ================================== */
#include "Crsf_Types.h"                     /* Common types of CRSF modules   */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/* ========================== EXPORTED MACROS =============================== */

/* ============================== TYPEDEFS ================================== */

/** \brief Enumeration used to signal if handler processes frame type */
typedef enum
{
    CRSF_FRAMETYPE_NOT_SUPPORTED = 0u, /**< Frame type is not processed by handler */
    CRSF_FRAMETYPE_SUPPORTED           /**< Frame type is processed by handler     */
}   crsf_FrameTypeStatus_t;


/** \brief Callback called for every received valid frame (eg. logging) */
typedef void ( crsf_FrameCallback_t ) ( crsf_Frame_t * const frame );


/** \brief Index of handler registered in application core */
typedef uint8_t crsf_HandlerIndex_t;


/** \brief Count of handlers registered in application core */
typedef uint8_t crsf_HandlerCount_t;


/** \brief Count of frames processed in one task */
typedef uint8_t crsf_FrameCount_t;

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */


#endif /* APPLAYER_CRSF_APP_TYPES_H */
