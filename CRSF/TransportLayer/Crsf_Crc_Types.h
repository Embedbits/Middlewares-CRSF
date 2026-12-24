/**
 * \defgroup Crsf_Crc Crsf_Crc
 * \ingroup Crsf
 * \brief CRSF CRC-8 calculation module
 */

/**
 * \author Mr.Nobody
 * \file Crsf_Crc_Types.h
 * \ingroup Crsf_Crc
 * \brief CRSF CRC-8 calculation module global types definition
 *
 * This file contains the types definitions used across the module and are
 * available for other modules through Port file.
 *
 */

#ifndef TRANSPORTLAYER_CRSF_CRC_TYPES_H
#define TRANSPORTLAYER_CRSF_CRC_TYPES_H
/* ============================== INCLUDES ================================== */
#include "Crsf_Types.h"                     /* Common types of CRSF modules   */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/* ========================== EXPORTED MACROS =============================== */

/* ============================== TYPEDEFS ================================== */

/** \brief CRC-8 value, register or lookup table item */
typedef uint8_t crsf_Crc8_t;


/** \brief CRC-8 polynomial (MSB first, x^8 omitted) */
typedef uint8_t crsf_CrcPolynomial_t;


/** \brief Index of CRC lookup table (0 - 255) */
typedef uint16_t crsf_CrcTableIndex_t;


/** \brief Index of bit within a byte during CRC calculation */
typedef uint8_t crsf_BitIndex_t;

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */


#endif /* TRANSPORTLAYER_CRSF_CRC_TYPES_H */
