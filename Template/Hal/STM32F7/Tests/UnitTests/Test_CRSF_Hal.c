/**
 * \author Mr.Nobody
 * \file Test_CRSF_Hal.c
 * \ingroup CRSF_Hal
 * \brief Unit tests of the Hal of the CRSF handler module (STM32F7 template).
 *
 * CRSF_Hal.c is compiled unchanged for host. The Usart and Gpio modules of
 * Mcal are mocked by CMock (MOCK_HEADERS in CMakeLists.txt); the configuration
 * passed to Usart_Init is captured, so the tests can fill the reception
 * buffer like the DMA and call the transmission complete callback like the
 * interrupt.
 */

/* ============================= INCLUDES =================================== */
#include "unity.h"                          /* Unity testing framework        */
#include "UtCommon.h"                       /* Common helpers of unit tests   */
#include "CRSF_Hal_Port.h"                  /* Module under test              */
#include "CRSF_Hal.h"                       /* Resources of the CRSF port     */
#include "MockUsart_Port.h"                 /* Usart module of Mcal (mock)    */
#include "MockGpio_Port.h"                  /* Gpio module of Mcal (mock)     */
/* ============================= TYPEDEFS =================================== */

/* ======================= FORWARD DECLARATIONS ============================= */

static usart_RequestState_t Ut_UsartInit_Capture( usart_BusConfig_t * const usartConfig, int numCalls );
static void                 Ut_Init_Ok( void );

/* ========================= SYMBOLIC CONSTANTS ============================= */

/** Baudrate of the flying platform side */
#define UT_BAUDRATE                         ( 416666u )

/** Size of the buffers of the tests */
#define UT_BUFFER_SIZE                      ( 64u )

/* ============================== MACROS ==================================== */

/* ========================== LOCAL VARIABLES =============================== */

/** Copy of the bus configuration passed to Usart_Init */
static usart_BusConfig_t ut_BusConfig;

/** Data configuration passed to Usart_Init (points to the static configuration of the Hal) */
static const usart_DataConfig_t *ut_DataConfig;

/** Count of Usart_Init calls */
static uint32_t ut_UsartInitCnt;

/* ======================= SETUP / TEARDOWN ================================= */

void setUp( void )
{
    ut_DataConfig   = USART_NULL_PTR;
    ut_UsartInitCnt = 0u;
}


void tearDown( void )
{
    /* Mocks are verified by generated runner */
}

/* =============================== TESTS ==================================== */

/**
 * \brief   CRSF_Hal_Init() configures the USART and starts the reception.
 *
 * \details Default configuration, Usart_Init, pull-up of the RX pin and
 *          reception start succeed.
 *
 * \par Expected results
 * - USART of CRSF_HAL_USART_BUS, 8N1, full duplex, pins of CRSF_Hal.h, requested baudrate.
 * - Transmission and reception by DMA, circular reception buffer of CRSF_HAL_RX_BUFFER_SIZE bytes.
 * - Transmission complete callback assigned, transmission reported as finished.
 */
void Ut_CRSF_Hal_Init_ConfiguresUsartAndStartsReception( void )
{
    Ut_Init_Ok();

    TEST_ASSERT_EQUAL_UINT32( 1u, ut_UsartInitCnt );
    TEST_ASSERT_EQUAL( CRSF_HAL_USART_BUS, ut_BusConfig.PeriphId );
    TEST_ASSERT_EQUAL_UINT32( UT_BAUDRATE, ut_BusConfig.BaudRate );
    TEST_ASSERT_EQUAL( USART_DATA_WIDTH_8, ut_BusConfig.DataWidth );
    TEST_ASSERT_EQUAL( USART_STOP_BITS_1, ut_BusConfig.StopBits );
    TEST_ASSERT_EQUAL( USART_PARITY_NONE, ut_BusConfig.Parity );
    TEST_ASSERT_EQUAL( USART_TRANSFER_MODE_TX_RX, ut_BusConfig.TransferMode );
    TEST_ASSERT_EQUAL( USART_HALF_DUPLEX_INACTIVE, ut_BusConfig.HalfDuplex );
    TEST_ASSERT_EQUAL( CRSF_HAL_TX_PIN, ut_BusConfig.BusTxPin );
    TEST_ASSERT_EQUAL( CRSF_HAL_RX_PIN, ut_BusConfig.BusRxPin );

    TEST_ASSERT_NOT_NULL( ut_DataConfig );
    TEST_ASSERT_EQUAL( USART_XFER_MODE_DMA, ut_DataConfig->TxMode );
    TEST_ASSERT_EQUAL( USART_XFER_MODE_DMA, ut_DataConfig->RxMode );
    TEST_ASSERT_EQUAL( USART_BUFFER_MODE_CIRCULAR, ut_DataConfig->RxBufferMode );
    TEST_ASSERT_EQUAL_UINT32( CRSF_HAL_RX_BUFFER_SIZE, ut_DataConfig->RxBufferSize );
    TEST_ASSERT_NOT_NULL( ut_DataConfig->RxBuffer );
    TEST_ASSERT_NOT_NULL( ut_DataConfig->TxCompleteCallback );

    TEST_ASSERT_EQUAL( CRSF_TX_FINISHED, CRSF_Hal_Get_TxStatus() );
}


/**
 * \brief   Failed initialization blocks transmission and reception.
 *
 * \details Usart_Init returns an error.
 *
 * \par Expected results
 * - No pull-up and no reception start.
 * - CRSF_Hal_Set_TxStart() does not start the USART, the transmission is reported as finished.
 * - CRSF_Hal_Get_RxData() returns 0 without reading the USART.
 */
void Ut_CRSF_Hal_Init_UsartError_NoTransfers( void )
{
    crsf_RawByte_t frame[ UT_BUFFER_SIZE ] = { 0u };

    Usart_Set_TxStop_IgnoreAndReturn( USART_REQUEST_OK );
    Usart_Set_RxStop_IgnoreAndReturn( USART_REQUEST_OK );
    Usart_Get_DefaultConfig_ExpectAnyArgsAndReturn( USART_REQUEST_OK );
    Usart_Init_ExpectAnyArgsAndReturn( USART_REQUEST_ERROR );

    CRSF_Hal_Init( UT_BAUDRATE );

    CRSF_Hal_Set_TxStart( frame, 10u );

    TEST_ASSERT_EQUAL( CRSF_TX_FINISHED, CRSF_Hal_Get_TxStatus() );
    TEST_ASSERT_EQUAL_UINT8( 0u, CRSF_Hal_Get_RxData( frame, UT_BUFFER_SIZE ) );
}


/**
 * \brief   Transmission is active until the transmission complete callback.
 *
 * \par Expected results
 * - Usart_Set_TxStart() gets the frame and its length.
 * - Status is CRSF_TX_ACTIVE after the start and CRSF_TX_FINISHED after the callback.
 */
void Ut_CRSF_Hal_Set_TxStart_ActiveUntilTxComplete( void )
{
    crsf_RawByte_t       frame[] = { 0xC8u, 0x04u, 0x0Bu, 0x00u, 0xC8u, 0x5Cu };

    Ut_Init_Ok();

    Usart_Set_TxStart_ExpectAndReturn( CRSF_HAL_USART_BUS, frame, sizeof( frame ), USART_REQUEST_OK );

    CRSF_Hal_Set_TxStart( frame, sizeof( frame ) );

    TEST_ASSERT_EQUAL( CRSF_TX_ACTIVE, CRSF_Hal_Get_TxStatus() );

    ut_DataConfig->TxCompleteCallback();

    TEST_ASSERT_EQUAL( CRSF_TX_FINISHED, CRSF_Hal_Get_TxStatus() );
}


/**
 * \brief   Rejected transmission start is reported as finished.
 *
 * \par Expected results
 * - Status is CRSF_TX_FINISHED (the transport layer does not wait for the transmission).
 */
void Ut_CRSF_Hal_Set_TxStart_Rejected_Finished( void )
{
    crsf_RawByte_t       frame[] = { 0xC8u, 0x02u, 0x0Bu, 0x00u };

    Ut_Init_Ok();

    Usart_Set_TxStart_ExpectAndReturn( CRSF_HAL_USART_BUS, frame, sizeof( frame ), USART_REQUEST_ERROR );

    CRSF_Hal_Set_TxStart( frame, sizeof( frame ) );

    TEST_ASSERT_EQUAL( CRSF_TX_FINISHED, CRSF_Hal_Get_TxStatus() );
}


/**
 * \brief   CRSF_Hal_Get_RxData() copies the bytes written by the DMA since the previous call.
 *
 * \details The test writes 10 bytes into the reception buffer, the write position is 10.
 *
 * \par Expected results
 * - The first read returns the 10 bytes in order, the second read returns 0.
 */
void Ut_CRSF_Hal_Get_RxData_ReturnsNewBytes( void )
{
    crsf_RawByte_t    rxData[ UT_BUFFER_SIZE ] = { 0u };
    usart_RxDataCnt_t writeIndex               = 10u;

    Ut_Init_Ok();

    for( usart_RxDataCnt_t byteIndex = 0u; writeIndex > byteIndex; byteIndex++ )
    {
        ut_DataConfig->RxBuffer[ byteIndex ] = (usart_RxData_t)( 0xA0u + byteIndex );
    }

    Usart_Get_RxCount_ExpectAndReturn( CRSF_HAL_USART_BUS, USART_NULL_PTR, USART_REQUEST_OK );
    Usart_Get_RxCount_IgnoreArg_rxCnt();
    Usart_Get_RxCount_ReturnThruPtr_rxCnt( &writeIndex );

    TEST_ASSERT_EQUAL_UINT8( 10u, CRSF_Hal_Get_RxData( rxData, UT_BUFFER_SIZE ) );

    for( usart_RxDataCnt_t byteIndex = 0u; writeIndex > byteIndex; byteIndex++ )
    {
        TEST_ASSERT_EQUAL_HEX8( 0xA0u + byteIndex, rxData[ byteIndex ] );
    }

    Usart_Get_RxCount_ExpectAndReturn( CRSF_HAL_USART_BUS, USART_NULL_PTR, USART_REQUEST_OK );
    Usart_Get_RxCount_IgnoreArg_rxCnt();
    Usart_Get_RxCount_ReturnThruPtr_rxCnt( &writeIndex );

    TEST_ASSERT_EQUAL_UINT8( 0u, CRSF_Hal_Get_RxData( rxData, UT_BUFFER_SIZE ) );
}


/**
 * \brief   CRSF_Hal_Get_RxData() copies at most the requested count of bytes.
 *
 * \par Expected results
 * - Of 10 received bytes the first read returns 4, the next read the remaining 6 in order.
 */
void Ut_CRSF_Hal_Get_RxData_LimitedByMaxLength( void )
{
    crsf_RawByte_t    rxData[ UT_BUFFER_SIZE ] = { 0u };
    usart_RxDataCnt_t writeIndex               = 10u;

    Ut_Init_Ok();

    for( usart_RxDataCnt_t byteIndex = 0u; writeIndex > byteIndex; byteIndex++ )
    {
        ut_DataConfig->RxBuffer[ byteIndex ] = (usart_RxData_t)byteIndex;
    }

    Usart_Get_RxCount_ExpectAndReturn( CRSF_HAL_USART_BUS, USART_NULL_PTR, USART_REQUEST_OK );
    Usart_Get_RxCount_IgnoreArg_rxCnt();
    Usart_Get_RxCount_ReturnThruPtr_rxCnt( &writeIndex );

    TEST_ASSERT_EQUAL_UINT8( 4u, CRSF_Hal_Get_RxData( rxData, 4u ) );
    TEST_ASSERT_EQUAL_HEX8( 3u, rxData[ 3 ] );

    Usart_Get_RxCount_ExpectAndReturn( CRSF_HAL_USART_BUS, USART_NULL_PTR, USART_REQUEST_OK );
    Usart_Get_RxCount_IgnoreArg_rxCnt();
    Usart_Get_RxCount_ReturnThruPtr_rxCnt( &writeIndex );

    TEST_ASSERT_EQUAL_UINT8( 6u, CRSF_Hal_Get_RxData( rxData, UT_BUFFER_SIZE ) );
    TEST_ASSERT_EQUAL_HEX8( 4u, rxData[ 0 ] );
    TEST_ASSERT_EQUAL_HEX8( 9u, rxData[ 5 ] );
}


/**
 * \brief   CRSF_Hal_Get_RxData() continues at the beginning of the circular buffer.
 *
 * \details The write position reaches the end of the buffer (CRSF_HAL_RX_BUFFER_SIZE - 6),
 *          then it wraps to 5.
 *
 * \par Expected results
 * - The second read returns the 6 bytes at the end of the buffer followed by the 5 bytes at its beginning.
 */
void Ut_CRSF_Hal_Get_RxData_WrapsAroundBufferEnd( void )
{
    crsf_RawByte_t    rxData[ UT_BUFFER_SIZE ] = { 0u };
    usart_RxDataCnt_t writeIndex               = CRSF_HAL_RX_BUFFER_SIZE - 6u;
    crsf_MsgLength_t  readCount                = 0u;

    Ut_Init_Ok();

    for( usart_RxDataCnt_t byteIndex = 0u; CRSF_HAL_RX_BUFFER_SIZE > byteIndex; byteIndex++ )
    {
        ut_DataConfig->RxBuffer[ byteIndex ] = (usart_RxData_t)byteIndex;
    }

    /* Bytes up to the write position are read in chunks of the test buffer */
    for( usart_RxDataCnt_t chunk = 0u; ( CRSF_HAL_RX_BUFFER_SIZE / UT_BUFFER_SIZE ) > chunk; chunk++ )
    {
        Usart_Get_RxCount_ExpectAndReturn( CRSF_HAL_USART_BUS, USART_NULL_PTR, USART_REQUEST_OK );
        Usart_Get_RxCount_IgnoreArg_rxCnt();
        Usart_Get_RxCount_ReturnThruPtr_rxCnt( &writeIndex );

        readCount += CRSF_Hal_Get_RxData( rxData, UT_BUFFER_SIZE );
    }

    TEST_ASSERT_EQUAL_UINT32( CRSF_HAL_RX_BUFFER_SIZE - 6u, readCount );

    writeIndex = 5u;

    Usart_Get_RxCount_ExpectAndReturn( CRSF_HAL_USART_BUS, USART_NULL_PTR, USART_REQUEST_OK );
    Usart_Get_RxCount_IgnoreArg_rxCnt();
    Usart_Get_RxCount_ReturnThruPtr_rxCnt( &writeIndex );

    TEST_ASSERT_EQUAL_UINT8( 11u, CRSF_Hal_Get_RxData( rxData, UT_BUFFER_SIZE ) );
    TEST_ASSERT_EQUAL_HEX8( (crsf_RawByte_t)( CRSF_HAL_RX_BUFFER_SIZE - 6u ), rxData[ 0 ] );
    TEST_ASSERT_EQUAL_HEX8( (crsf_RawByte_t)( CRSF_HAL_RX_BUFFER_SIZE - 1u ), rxData[ 5 ] );
    TEST_ASSERT_EQUAL_HEX8( 0u, rxData[ 6 ] );
    TEST_ASSERT_EQUAL_HEX8( 4u, rxData[ 10 ] );
}


/**
 * \brief   CRSF_Hal_Get_RxData() returns 0 when the write position is not available or without buffer.
 *
 * \par Expected results
 * - Usart_Get_RxCount() error: 0 bytes.
 * - Null buffer: 0 bytes, the USART is not read.
 */
void Ut_CRSF_Hal_Get_RxData_ErrorOrNullBuffer_Zero( void )
{
    crsf_RawByte_t rxData[ UT_BUFFER_SIZE ] = { 0u };

    Ut_Init_Ok();

    Usart_Get_RxCount_ExpectAnyArgsAndReturn( USART_REQUEST_ERROR );

    TEST_ASSERT_EQUAL_UINT8( 0u, CRSF_Hal_Get_RxData( rxData, UT_BUFFER_SIZE ) );
    TEST_ASSERT_EQUAL_UINT8( 0u, CRSF_Hal_Get_RxData( CRSF_NULL_PTR, UT_BUFFER_SIZE ) );
}

/* ========================== LOCAL FUNCTIONS =============================== */

/**
 * \brief Stub of Usart_Init - stores the configuration
 *
 * \param usartConfig [in]: Bus configuration
 * \param numCalls    [in]: Count of previous calls
 *
 * \return USART_REQUEST_OK
 */
static usart_RequestState_t Ut_UsartInit_Capture( usart_BusConfig_t * const usartConfig, int numCalls )
{
    (void)numCalls;

    ut_BusConfig  = *usartConfig;
    ut_DataConfig = usartConfig->DataConfig;
    ut_UsartInitCnt++;

    return ( USART_REQUEST_OK );
}


/** \brief Successful initialization of the Hal */
static void Ut_Init_Ok( void )
{
    Usart_Set_TxStop_IgnoreAndReturn( USART_REQUEST_OK );
    Usart_Set_RxStop_IgnoreAndReturn( USART_REQUEST_OK );
    Usart_Get_DefaultConfig_ExpectAnyArgsAndReturn( USART_REQUEST_OK );
    Usart_Init_StubWithCallback( Ut_UsartInit_Capture );
    Gpio_Set_PinPull_ExpectAndReturn( (gpio_PortId_t)USART_BIT_MASK_DECODE_PORT( (uint32_t)CRSF_HAL_RX_PIN ),
                                      (gpio_PinId_t)USART_BIT_MASK_DECODE_PIN( (uint32_t)CRSF_HAL_RX_PIN ),
                                      GPIO_PIN_PULL_UP,
                                      GPIO_REQUEST_OK );
    Usart_Set_RxStart_ExpectAndReturn( CRSF_HAL_USART_BUS, USART_REQUEST_OK );

    CRSF_Hal_Init( UT_BAUDRATE );

    Usart_Init_StubWithCallback( NULL );
}
