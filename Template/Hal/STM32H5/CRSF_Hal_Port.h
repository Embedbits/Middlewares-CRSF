/**
 * \author Mr.Nobody
 * \file CRSF_Hal_Port.h
 * \ingroup CRSF_Hal
 * \brief Hal of the CRSF handler module public functionality
 *
 * Hardware interface used by the USART physical layer of the CrossFire (CRSF)
 * handler module. The Hal of the project (Bsp/Hal/CRSF_Hal_Hal, library CRSF_Hal_Lib)
 * implements it over the Usart module of Mcal:
 * - Reception runs continuously into a circular DMA buffer, received bytes
 *   are read by \ref CRSF_Hal_Get_RxData (non-blocking).
 * - Full duplex UART 8N1 (flying platform side, 416666 Bauds by default).
 * - Transmission by DMA, the end of transmission is reported by
 *   \ref CRSF_Hal_Get_TxStatus.
 *
 */

#ifndef CRSF_HAL_CRSF_HAL_PORT_H
#define CRSF_HAL_CRSF_HAL_PORT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================== INCLUDES ================================== */
#include "CRSF_Hal_Types.h"                 /* Module types definition        */
/* ============================== TYPEDEFS ================================== */

/* ========================== SYMBOLIC CONSTANTS ============================ */

/* ========================== EXPORTED MACROS =============================== */

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */

void                        CRSF_Hal_Init               ( crsf_Baudrate_t baudrate );

void                        CRSF_Hal_Set_TxStart        ( crsf_RawByte_t * const buffer,
                                                          crsf_MsgLength_t length );

crsf_TxStatus_t             CRSF_Hal_Get_TxStatus       ( void );

crsf_MsgLength_t            CRSF_Hal_Get_RxData         ( crsf_RawByte_t * const buffer,
                                                          crsf_MsgLength_t maxLength );

#ifdef __cplusplus
}
#endif

#endif /* CRSF_HAL_CRSF_HAL_PORT_H */
