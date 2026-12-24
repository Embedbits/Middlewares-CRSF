/**
 * \author Mr.Nobody
 * \file CRSF_Hal.h
 * \ingroup CRSF_Hal
 * \brief Hal of the CRSF handler module common functionality header file.
 *
 * This file contains the common functionality used internally by the module -
 * the hardware resources of the CRSF port. Template of the Hal of the project:
 * adapt them to the board (or define them as compile definitions of the
 * library CRSF_Hal_Lib). STM32H7 default: USART1, TX PA9, RX PA10, DMA1
 * streams 0 (TX) and 1 (RX) - DMAMUX routes any request to any stream
 * (STM32H7R/S: GPDMA1 channels 0 and 1). The reception buffer must be in a
 * RAM the DMA can access (not DTCM).
 *
 */

#ifndef CRSF_HAL_CRSF_HAL_H
#define CRSF_HAL_CRSF_HAL_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================= INCLUDES =================================== */
#include "CRSF_Hal_Types.h"                 /* Module types definitions       */
#include "Usart_Port.h"                     /* Usart module of Mcal           */
/* ============================= TYPEDEFS =================================== */

/* ========================= SYMBOLIC CONSTANTS ============================= */

#ifndef CRSF_HAL_USART_BUS
/** USART of the CRSF port */
#define CRSF_HAL_USART_BUS               ( USART_BUS_1 )
#endif

#ifndef CRSF_HAL_TX_PIN
/** TX pin of the CRSF port */
#define CRSF_HAL_TX_PIN                  ( USART_TX_PIN_BUS1_PA9 )
#endif

#ifndef CRSF_HAL_RX_PIN
/** RX pin of the CRSF port */
#define CRSF_HAL_RX_PIN                  ( USART_RX_PIN_BUS1_PA10 )
#endif

#ifndef CRSF_HAL_TX_DMA_PERIPH
/** DMA peripheral of the transmission */
#define CRSF_HAL_TX_DMA_PERIPH           ( USART_DMA_PERIPH_1 )
#endif

#ifndef CRSF_HAL_TX_DMA_CHANNEL
/** DMA channel of the transmission */
#define CRSF_HAL_TX_DMA_CHANNEL          ( USART_DMA_CHANNEL_0 )
#endif

#ifndef CRSF_HAL_RX_DMA_PERIPH
/** DMA peripheral of the reception */
#define CRSF_HAL_RX_DMA_PERIPH           ( USART_DMA_PERIPH_1 )
#endif

#ifndef CRSF_HAL_RX_DMA_CHANNEL
/** DMA channel of the reception */
#define CRSF_HAL_RX_DMA_CHANNEL          ( USART_DMA_CHANNEL_1 )
#endif

#ifndef CRSF_HAL_IRQ_PRIORITY
/** Interrupt priority of the USART and its DMA channels */
#define CRSF_HAL_IRQ_PRIORITY            ( 5u )
#endif

#ifndef CRSF_HAL_RX_BUFFER_SIZE
/** Size of the circular reception buffer in bytes - at least 4 frames (64 B) for a task period of 1 ms */
#define CRSF_HAL_RX_BUFFER_SIZE          ( 256u )
#endif

/* ========================= EXPORTED MACROS ================================ */

/* ========================= EXPORTED VARIABLES ============================= */

/* ======================== EXPORTED FUNCTIONS ============================== */

#ifdef __cplusplus
}
#endif

#endif /* CRSF_HAL_CRSF_HAL_H */
