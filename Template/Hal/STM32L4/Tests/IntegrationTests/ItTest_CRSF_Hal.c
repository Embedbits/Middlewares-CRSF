/**
 * \author Mr.Nobody
 * \file ItTest_CRSF_Hal.c
 * \ingroup CRSF_Hal
 * \brief Integration tests of the Hal of the CRSF handler module on target (STM32L4 template).
 *
 * The Hal runs on bus A of the fixture feature UART_PAIR of the board
 * inventory (CRSF_Hal.c compiled by this test set with
 * ItCRSF_Hal_Config.h), the test drives bus B of the pair directly by the
 * Usart module of Mcal (peer, DMA, circular reception buffer). TX of each
 * UART is wired to RX of the other one, eg. NUCLEO-L4R5ZI
 * UART_PAIR: { A_BUS: '3', A_TX: PC10, A_RX: PC11, B_BUS: '5', B_TX: PC12, B_RX: PD2,
 *              A_TX_DMA: DMA1_CHANNEL2, A_RX_DMA: DMA1_CHANNEL3, B_TX_DMA: DMA2_CHANNEL1, B_RX_DMA: DMA2_CHANNEL2 }:
 *
 *      Hal   USART3 TX  PC10  ------>  PD2   UART5 RX   peer
 *      Hal   USART3 RX  PC11  <------  PC12  UART5 TX   peer
 *
 * The DMA channels of both buses are parameters of the pair (fixed DMA
 * request mapping of STM32L4 without DMAMUX, the same channels by DMAMUX1
 * on STM32L4+).
 *
 * 416666 Bd 8N1. Every test case runs after system reset of the target. The
 * tests are ignored on a board without the parameters of the pair (UARTs,
 * pins and DMA channels). Target
 * specific code (entry point, initialization, fault handlers) is in
 * ItTarget_CRSF_Hal.c.
 */

/* ============================= INCLUDES =================================== */
#include "unity.h"                          /* Unity testing framework        */
#include "IntegrationTesting.h"             /* Integration testing on target  */
#include "CRSF_Hal_Port.h"                  /* Module under test              */
#include "ItCRSF_Hal_Config.h"              /* Bus A of the pair - Hal        */
#include "Usart_Port.h"                     /* Peer UART (bus B of the pair)  */
#include "Gpio_Port.h"                      /* Pull-up of the RX pin of peer  */
/* ============================= TYPEDEFS =================================== */

/* ======================= FORWARD DECLARATIONS ============================= */

static void             It_Hal_Peer_Init     ( void );
static void             It_Hal_Peer_Send     ( usart_TxData_t * const data, usart_TxDataCnt_t dataCnt );
static usart_RxDataCnt_t It_Hal_Peer_Receive ( usart_RxData_t * const data, usart_RxDataCnt_t dataCnt );
static crsf_MsgLength_t It_Hal_Read          ( crsf_RawByte_t * const data, crsf_MsgLength_t dataCnt );
static void             It_Hal_PeerTxComplete( void );

/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Baudrate of the flying platform side */
#define IT_HAL_BAUDRATE                     ( 416666u )

/** Count of polls before a wait fails (some 100 ms) */
#define IT_HAL_WAIT_LOOPS                   ( 2000000u )

/** Size of the circular reception buffer of the peer */
#define IT_HAL_PEER_RX_SIZE                 ( 128u )

/** Interrupt priority of the peer UART */
#define IT_HAL_PEER_IRQ_PRIORITY            ( 5u )

/** Size of the test data blocks */
#define IT_HAL_BLOCK_SIZE                   ( 100u )

/** Count of blocks of the wrap test (more data than the reception buffer of the Hal) */
#define IT_HAL_BLOCK_CNT                    ( 3u )

#if defined(IT_FEATURE_UART_PAIR_B_BUS)    && \
    defined(IT_FEATURE_UART_PAIR_A_TX_DMA) && \
    defined(IT_FEATURE_UART_PAIR_B_TX_DMA)
    /** The pair of UARTs and its DMA channels are known for the board */
    #define IT_HAL_PAIR_AVAILABLE           ( 1u )
    #define IT_HAL_PEER_BUS                 IT_HAL_BUS( IT_FEATURE_UART_PAIR_B_BUS )
    #define IT_HAL_PEER_TX_PIN              IT_HAL_TX_PIN( IT_FEATURE_UART_PAIR_B_BUS, IT_FEATURE_UART_PAIR_B_TX )
    #define IT_HAL_PEER_RX_PIN              IT_HAL_RX_PIN( IT_FEATURE_UART_PAIR_B_BUS, IT_FEATURE_UART_PAIR_B_RX )
    #define IT_HAL_PEER_TX_DMA              IT_HAL_TX_DMA( IT_FEATURE_UART_PAIR_B_BUS, IT_FEATURE_UART_PAIR_B_TX_DMA )
    #define IT_HAL_PEER_RX_DMA              IT_HAL_RX_DMA( IT_FEATURE_UART_PAIR_B_BUS, IT_FEATURE_UART_PAIR_B_RX_DMA )
#else
    /** No pair of UARTs with DMA channels known for the board - the tests are ignored (placeholders) */
    #define IT_HAL_PAIR_AVAILABLE           ( 0u )
    #define IT_HAL_PEER_BUS                 ( USART_BUS_2 )
    #define IT_HAL_PEER_TX_PIN              ( USART_TX_PIN_UNUSED )
    #define IT_HAL_PEER_RX_PIN              ( USART_RX_PIN_UNUSED )
    #define IT_HAL_PEER_TX_DMA              ( USART_TX_DMA_UNUSED )
    #define IT_HAL_PEER_RX_DMA              ( USART_RX_DMA_UNUSED )
#endif /* IT_FEATURE_UART_PAIR_B_BUS, IT_FEATURE_UART_PAIR_A_TX_DMA, IT_FEATURE_UART_PAIR_B_TX_DMA */

/* ============================== MACROS ==================================== */

/* ========================== LOCAL VARIABLES =============================== */

/** Data handling configuration of the peer UART */
static usart_DataConfig_t itHal_PeerDataConfig;

/** Circular reception buffer of the peer */
static usart_RxData_t itHal_PeerRxBuffer[ IT_HAL_PEER_RX_SIZE ];

/** Position of the next byte to be read from the reception buffer of the peer */
static usart_RxDataCnt_t itHal_PeerReadIndex = 0u;

/** Transmission of the peer finished */
static volatile usart_FunctionState_t itHal_PeerTxDone = USART_FUNCTION_ACTIVE;

/** Data sent by the test */
static usart_TxData_t itHal_TxData[ IT_HAL_BLOCK_SIZE * IT_HAL_BLOCK_CNT ];

/** Data received by the test */
static crsf_RawByte_t itHal_RxData[ IT_HAL_BLOCK_SIZE * IT_HAL_BLOCK_CNT ];

/* ======================= SETUP / TEARDOWN ================================= */

void setUp( void )
{
#if ( 0u == IT_HAL_PAIR_AVAILABLE )
    TEST_IGNORE_MESSAGE( "No pair of UARTs (fixture feature UART_PAIR with its pins) known for the board" );
#else
    for( usart_TxDataCnt_t byteIndex = 0u; ( IT_HAL_BLOCK_SIZE * IT_HAL_BLOCK_CNT ) > byteIndex; byteIndex++ )
    {
        itHal_TxData[ byteIndex ] = (usart_TxData_t)( byteIndex * 7u + 3u );
        itHal_RxData[ byteIndex ] = 0u;
    }

    It_Hal_Peer_Init();
    CRSF_Hal_Init( IT_HAL_BAUDRATE );
#endif /* IT_HAL_PAIR_AVAILABLE */
}


void tearDown( void )
{
    /* Every test case runs after system reset */
}

/* =============================== TESTS ==================================== */

/**
 * \brief   Initialized Hal has nothing received and no transmission running.
 *
 * \par Expected results
 * - CRSF_Hal_Get_TxStatus() returns CRSF_TX_FINISHED.
 * - CRSF_Hal_Get_RxData() returns 0 bytes.
 */
void It_CRSF_Hal_Init_IdleState( void )
{
    TEST_ASSERT_EQUAL( CRSF_TX_FINISHED, CRSF_Hal_Get_TxStatus() );
    TEST_ASSERT_EQUAL_UINT8( 0u, CRSF_Hal_Get_RxData( itHal_RxData, IT_HAL_BLOCK_SIZE ) );
}


/**
 * \brief   Frame transmitted by the Hal is received by the peer.
 *
 * \details 26 bytes (size of an RC channels frame) by CRSF_Hal_Set_TxStart().
 *
 * \par Expected results
 * - Transmission status becomes CRSF_TX_FINISHED.
 * - The peer receives the 26 bytes unchanged.
 */
void It_CRSF_Hal_Set_TxStart_FrameReceivedByPeer( void )
{
    const crsf_MsgLength_t frameLen = 26u;
    crsf_TxStatus_t        txStatus = CRSF_TX_ACTIVE;
    usart_RxDataCnt_t      rxCount  = 0u;

    CRSF_Hal_Set_TxStart( itHal_TxData, frameLen );

    for( uint32_t loop = 0u;
         ( IT_HAL_WAIT_LOOPS > loop     ) &&
         ( CRSF_TX_FINISHED != txStatus );
         loop++ )
    {
        txStatus = CRSF_Hal_Get_TxStatus();
    }

    TEST_ASSERT_EQUAL( CRSF_TX_FINISHED, txStatus );

    rxCount = It_Hal_Peer_Receive( itHal_RxData, frameLen );

    TEST_ASSERT_EQUAL_UINT32( frameLen, rxCount );
    TEST_ASSERT_EQUAL_HEX8_ARRAY( itHal_TxData, itHal_RxData, frameLen );
}


/**
 * \brief   Bytes sent by the peer are read by CRSF_Hal_Get_RxData().
 *
 * \details The peer sends 64 bytes (maximal frame) by DMA.
 *
 * \par Expected results
 * - The Hal reads the 64 bytes in order.
 */
void It_CRSF_Hal_Get_RxData_BytesSentByPeer( void )
{
    const crsf_MsgLength_t dataCnt = 64u;

    It_Hal_Peer_Send( itHal_TxData, dataCnt );

    TEST_ASSERT_EQUAL_UINT32( dataCnt, It_Hal_Read( itHal_RxData, dataCnt ) );
    TEST_ASSERT_EQUAL_HEX8_ARRAY( itHal_TxData, itHal_RxData, dataCnt );
}


/**
 * \brief   Reception continues over the end of the circular buffer of the Hal.
 *
 * \details The peer sends 3 blocks of 100 bytes (more than the 256 bytes of the
 *          reception buffer), the Hal reads each block before the next one is sent.
 *
 * \par Expected results
 * - All 300 bytes are read in order.
 */
void It_CRSF_Hal_Get_RxData_WrapsAroundBuffer( void )
{
    for( usart_TxDataCnt_t block = 0u; IT_HAL_BLOCK_CNT > block; block++ )
    {
        const usart_TxDataCnt_t blockOffset = block * IT_HAL_BLOCK_SIZE;

        It_Hal_Peer_Send( &itHal_TxData[ blockOffset ], IT_HAL_BLOCK_SIZE );

        TEST_ASSERT_EQUAL_UINT32( IT_HAL_BLOCK_SIZE, It_Hal_Read( &itHal_RxData[ blockOffset ], IT_HAL_BLOCK_SIZE ) );
    }

    TEST_ASSERT_EQUAL_HEX8_ARRAY( itHal_TxData, itHal_RxData, IT_HAL_BLOCK_SIZE * IT_HAL_BLOCK_CNT );
}

/* ========================== LOCAL FUNCTIONS =============================== */

/** \brief Initializes the peer UART (bus B of the pair) - 8N1, DMA, continuous reception */
static void It_Hal_Peer_Init( void )
{
    usart_BusConfig_t    busConfig;
    usart_RequestState_t initState = USART_REQUEST_ERROR;

    itHal_PeerReadIndex = 0u;
    itHal_PeerTxDone    = USART_FUNCTION_ACTIVE;

    itHal_PeerDataConfig.TxMode             = USART_XFER_MODE_DMA;
    itHal_PeerDataConfig.RxMode             = USART_XFER_MODE_DMA;
    itHal_PeerDataConfig.RxBuffer           = itHal_PeerRxBuffer;
    itHal_PeerDataConfig.RxBufferSize       = IT_HAL_PEER_RX_SIZE;
    itHal_PeerDataConfig.RxBufferMode       = USART_BUFFER_MODE_CIRCULAR;
    itHal_PeerDataConfig.RxEndMode          = USART_RX_END_NONE;
    itHal_PeerDataConfig.TxDma              = IT_HAL_PEER_TX_DMA;
    itHal_PeerDataConfig.RxDma              = IT_HAL_PEER_RX_DMA;
    itHal_PeerDataConfig.TxDmaPriority      = USART_DMA_PRIORITY_LOW;
    itHal_PeerDataConfig.RxDmaPriority      = USART_DMA_PRIORITY_HIGH;
    itHal_PeerDataConfig.IrqPriority        = IT_HAL_PEER_IRQ_PRIORITY;
    itHal_PeerDataConfig.TxCompleteCallback = It_Hal_PeerTxComplete;
    itHal_PeerDataConfig.RxHalfCallback     = USART_NULL_PTR;
    itHal_PeerDataConfig.RxCompleteCallback = USART_NULL_PTR;
    itHal_PeerDataConfig.RxEndCallback      = USART_NULL_PTR;
    itHal_PeerDataConfig.ErrorCallback      = USART_NULL_PTR;

    initState = Usart_Get_DefaultConfig( &busConfig );
    TEST_ASSERT_EQUAL( USART_REQUEST_OK, initState );

    busConfig.PeriphId     = IT_HAL_PEER_BUS;
    busConfig.BaudRate     = IT_HAL_BAUDRATE;
    busConfig.DataWidth    = USART_DATA_WIDTH_8;
    busConfig.StopBits     = USART_STOP_BITS_1;
    busConfig.Parity       = USART_PARITY_NONE;
    busConfig.TransferMode = USART_TRANSFER_MODE_TX_RX;
    busConfig.HalfDuplex   = USART_HALF_DUPLEX_INACTIVE;
    busConfig.BusTxPin     = IT_HAL_PEER_TX_PIN;
    busConfig.BusRxPin     = IT_HAL_PEER_RX_PIN;
    busConfig.DataConfig   = &itHal_PeerDataConfig;

    initState = Usart_Init( &busConfig );
    TEST_ASSERT_EQUAL( USART_REQUEST_OK, initState );

    TEST_ASSERT_EQUAL( GPIO_REQUEST_OK,
                       Gpio_Set_PinPull( (gpio_PortId_t)USART_BIT_MASK_DECODE_PORT( (uint32_t)IT_HAL_PEER_RX_PIN ),
                                         (gpio_PinId_t)USART_BIT_MASK_DECODE_PIN( (uint32_t)IT_HAL_PEER_RX_PIN ),
                                         GPIO_PIN_PULL_UP ) );

    initState = Usart_Set_RxStart( IT_HAL_PEER_BUS );
    TEST_ASSERT_EQUAL( USART_REQUEST_OK, initState );
}


/**
 * \brief Sends data by the peer and waits for the end of the transmission
 *
 * \param data    [in]: Data
 * \param dataCnt [in]: Count of bytes
 */
static void It_Hal_Peer_Send( usart_TxData_t * const data, usart_TxDataCnt_t dataCnt )
{
    usart_FunctionState_t txDone = USART_FUNCTION_INACTIVE;

    itHal_PeerTxDone = USART_FUNCTION_INACTIVE;

    TEST_ASSERT_EQUAL( USART_REQUEST_OK, Usart_Set_TxStart( IT_HAL_PEER_BUS, data, dataCnt ) );

    for( uint32_t loop = 0u;
         ( IT_HAL_WAIT_LOOPS     >  loop   ) &&
         ( USART_FUNCTION_ACTIVE != txDone );
         loop++ )
    {
        txDone = itHal_PeerTxDone;
    }

    TEST_ASSERT_EQUAL( USART_FUNCTION_ACTIVE, txDone );
}


/**
 * \brief Waits for data received by the peer and copies them
 *
 * \param data    [out]: Destination
 * \param dataCnt [in]: Expected count of bytes
 *
 * \return Count of copied bytes
 */
static usart_RxDataCnt_t It_Hal_Peer_Receive( usart_RxData_t * const data, usart_RxDataCnt_t dataCnt )
{
    usart_RxDataCnt_t readCnt    = 0u;
    usart_RxDataCnt_t writeIndex = 0u;

    for( uint32_t loop = 0u;
         ( IT_HAL_WAIT_LOOPS > loop    ) &&
         ( dataCnt           > readCnt );
         loop++ )
    {
        const usart_RequestState_t rxState = Usart_Get_RxCount( IT_HAL_PEER_BUS, &writeIndex );

        if( USART_REQUEST_OK == rxState )
        {
            writeIndex = (usart_RxDataCnt_t)( writeIndex % IT_HAL_PEER_RX_SIZE );

            for( ;
                 ( writeIndex != itHal_PeerReadIndex ) &&
                 ( dataCnt    >  readCnt             );
                 readCnt++ )
            {
                data[ readCnt ]     = itHal_PeerRxBuffer[ itHal_PeerReadIndex ];
                itHal_PeerReadIndex = (usart_RxDataCnt_t)( ( itHal_PeerReadIndex + 1u ) % IT_HAL_PEER_RX_SIZE );
            }
        }
        else
        {
            /* Write position not available */
        }
    }

    return ( readCnt );
}


/**
 * \brief Reads data received by the Hal until the expected count or timeout
 *
 * \param data    [out]: Destination
 * \param dataCnt [in]: Expected count of bytes
 *
 * \return Count of read bytes
 */
static crsf_MsgLength_t It_Hal_Read( crsf_RawByte_t * const data, crsf_MsgLength_t dataCnt )
{
    crsf_MsgLength_t readCnt = 0u;

    for( uint32_t loop = 0u;
         ( IT_HAL_WAIT_LOOPS > loop    ) &&
         ( dataCnt           > readCnt );
         loop++ )
    {
        readCnt += CRSF_Hal_Get_RxData( &data[ readCnt ], dataCnt - readCnt );
    }

    return ( readCnt );
}


/** \brief Transmission complete callback of the peer (interrupt context) */
static void It_Hal_PeerTxComplete( void )
{
    itHal_PeerTxDone = USART_FUNCTION_ACTIVE;
}
