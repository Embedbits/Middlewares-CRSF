/**
 * \defgroup Crsf_Phy Crsf_Phy
 * \ingroup Crsf
 * \brief CRSF Physical Layer (PL) module
 */

/**
 * \author Mr.Nobody
 * \file Crsf_Phy_Types.h
 * \ingroup Crsf_Phy
 * \brief CRSF Physical Layer (PL) module global types definition
 *
 * This file contains the types definitions used across the module and are
 * available for other modules through Port file. The file is C compatible,
 * so it can be included also by C modules (eg. HAL layer used by physical
 * layer implementation).
 *
 */

#ifndef PHYSICALLAYER_CRSF_PHY_TYPES_H
#define PHYSICALLAYER_CRSF_PHY_TYPES_H
/* ============================== INCLUDES ================================== */
#include "Crsf_Types.h"                     /* Common types of CRSF modules   */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/* ========================== EXPORTED MACROS =============================== */

/* ============================== TYPEDEFS ================================== */

/** \brief Baudrate configuration
 * - Range: 0 - 4 294 967 295 bit/s
 * - Step size: 1 bit/s
 * - Offset: 0 bit/s
 */
typedef uint32_t crsf_Baudrate_t;


/** \brief Enumeration used to signal actual status of frame transmission */
typedef enum
{
    CRSF_TX_ACTIVE = 0u, /**< Frame is being transmitted */
    CRSF_TX_FINISHED     /**< Frame has been transmitted */
}   crsf_TxStatus_t;

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */


#endif /* PHYSICALLAYER_CRSF_PHY_TYPES_H */
