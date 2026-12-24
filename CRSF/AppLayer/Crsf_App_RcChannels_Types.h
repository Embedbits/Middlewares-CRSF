/**
 * \defgroup Crsf_App_RcChannels Crsf_App_RcChannels
 * \ingroup Crsf
 * \brief CRSF 0x16 RC channels module - receiver with failsafe detection
 */

/**
 * \author Mr.Nobody
 * \file Crsf_App_RcChannels_Types.h
 * \ingroup Crsf_App_RcChannels
 * \brief CRSF 0x16 RC channels module global types definition
 *
 * This file contains the types definitions used across the module and are
 * available for other modules through Port file.
 *
 */

#ifndef APPLAYER_CRSF_APP_RCCHANNELS_TYPES_H
#define APPLAYER_CRSF_APP_RCCHANNELS_TYPES_H
/* ============================== INCLUDES ================================== */
#include "Crsf_Types.h"                     /* Common types of CRSF modules   */
#include "Crsf_App_Codec_Types.h"           /* Payload of RC channels frame   */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/* ========================== EXPORTED MACROS =============================== */

/* ============================== TYPEDEFS ================================== */

/** \brief Enumeration used to signal state of the link (RC channels reception) */
typedef enum
{
    CRSF_LINK_LOST = 0u, /**< No RC channels received within failsafe timeout */
    CRSF_LINK_ACTIVE     /**< RC channels are received                        */
}   crsf_LinkState_t;


/** \brief Callback called with every received RC channels frame */
typedef void ( crsf_RcChannelsCallback_t ) ( crsf_RcChannels_t * const channels );


/** \brief Callback called when the link state changes (failsafe) */
typedef void ( crsf_LinkStateCallback_t ) ( crsf_LinkState_t linkState );

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */


#endif /* APPLAYER_CRSF_APP_RCCHANNELS_TYPES_H */
