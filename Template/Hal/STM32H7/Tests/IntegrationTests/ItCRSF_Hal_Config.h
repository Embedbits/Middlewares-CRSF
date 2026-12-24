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
 * (USART_TX_PIN_BUS<n>_<pin>). The DMA channels of the Hal stay the defaults
 * of CRSF_Hal.h (DMA1 streams 0 and 1, STM32H7R/S GPDMA1 channels 0 and
 * 1), the peer of the test uses streams (channels) 2 and 3.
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

#if defined(IT_FEATURE_UART_PAIR_A_BUS)
    #define CRSF_HAL_USART_BUS           IT_HAL_BUS( IT_FEATURE_UART_PAIR_A_BUS )
    #define CRSF_HAL_TX_PIN              IT_HAL_TX_PIN( IT_FEATURE_UART_PAIR_A_BUS, IT_FEATURE_UART_PAIR_A_TX )
    #define CRSF_HAL_RX_PIN              IT_HAL_RX_PIN( IT_FEATURE_UART_PAIR_A_BUS, IT_FEATURE_UART_PAIR_A_RX )
#endif /* IT_FEATURE_UART_PAIR_A_BUS */

#endif /* CRSF_HAL_ITCRSF_HAL_CONFIG_H */
