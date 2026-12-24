/**
 * \author Mr.Nobody
 * \file ItCRSF_Hal_Config.h
 * \ingroup CRSF_Hal
 * \brief Resources of the Hal under test - bus A of the fixture feature UART_PAIR.
 *
 * Force-included into CRSF_Hal.c compiled by the integration test set
 * (CMakeLists.txt). The pair of UARTs comes from the parameters of the fixture
 * feature UART_PAIR of the board inventory (EmBi_Tester,
 * IntegrationTestBoards.yml), compile definitions IT_FEATURE_UART_PAIR_<KEY>:
 * A_BUS the number of the UART (USART_BUS_<n>), A_TX / A_RX its pins
 * (USART_TX_PIN_BUS<n>_<pin>), A_TX_DMA / A_RX_DMA its DMA channels
 * (USART_TX_DMA_BUS<n>_<dma>, eg. DMA1_CHANNEL2). STM32L4 without DMAMUX
 * has a fixed DMA request mapping - the channels depend on the UART and are
 * part of the parameters of the pair (same channels on STM32L4+ by DMAMUX1).
 */

#ifndef CRSF_HAL_ITCRSF_HAL_CONFIG_H
#define CRSF_HAL_ITCRSF_HAL_CONFIG_H
/* ============================= INCLUDES =================================== */

/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Names of the Usart module of Mcal from the parameters (two levels: the parameters are expanded first) */
#define IT_HAL_BUS_( NUM )                  USART_BUS_##NUM
#define IT_HAL_BUS( NUM )                   IT_HAL_BUS_( NUM )
#define IT_HAL_TX_PIN_( NUM, PIN )          USART_TX_PIN_BUS##NUM##_##PIN
#define IT_HAL_TX_PIN( NUM, PIN )           IT_HAL_TX_PIN_( NUM, PIN )
#define IT_HAL_RX_PIN_( NUM, PIN )          USART_RX_PIN_BUS##NUM##_##PIN
#define IT_HAL_RX_PIN( NUM, PIN )           IT_HAL_RX_PIN_( NUM, PIN )
#define IT_HAL_TX_DMA_( NUM, DMA )          USART_TX_DMA_BUS##NUM##_##DMA
#define IT_HAL_TX_DMA( NUM, DMA )           IT_HAL_TX_DMA_( NUM, DMA )
#define IT_HAL_RX_DMA_( NUM, DMA )          USART_RX_DMA_BUS##NUM##_##DMA
#define IT_HAL_RX_DMA( NUM, DMA )           IT_HAL_RX_DMA_( NUM, DMA )

#if defined(IT_FEATURE_UART_PAIR_A_BUS)
    #define CRSF_HAL_USART_BUS           IT_HAL_BUS( IT_FEATURE_UART_PAIR_A_BUS )
    #define CRSF_HAL_TX_PIN              IT_HAL_TX_PIN( IT_FEATURE_UART_PAIR_A_BUS, IT_FEATURE_UART_PAIR_A_TX )
    #define CRSF_HAL_RX_PIN              IT_HAL_RX_PIN( IT_FEATURE_UART_PAIR_A_BUS, IT_FEATURE_UART_PAIR_A_RX )
#endif /* IT_FEATURE_UART_PAIR_A_BUS */

#if defined(IT_FEATURE_UART_PAIR_A_TX_DMA)
    #define CRSF_HAL_TX_DMA              IT_HAL_TX_DMA( IT_FEATURE_UART_PAIR_A_BUS, IT_FEATURE_UART_PAIR_A_TX_DMA )
    #define CRSF_HAL_RX_DMA              IT_HAL_RX_DMA( IT_FEATURE_UART_PAIR_A_BUS, IT_FEATURE_UART_PAIR_A_RX_DMA )
#endif /* IT_FEATURE_UART_PAIR_A_TX_DMA */

#endif /* CRSF_HAL_ITCRSF_HAL_CONFIG_H */
