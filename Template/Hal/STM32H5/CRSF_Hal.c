/**
 * \author Mr.Nobody
 * \file CRSF_Hal.c
 * \ingroup CRSF_Hal
 * \brief Hal of the CRSF handler module over the Usart module of Mcal (STM32H5 template).
 *
 * Template of the Hal of the project: copied into Bsp/Hal/CRSF_Hal_Hal the first
 * time the project is configured, never overwritten afterwards - adapt the
 * resources in CRSF_Hal.h to the board.
 * - USART 8N1, full duplex, transmission and reception by DMA.
 * - Reception runs continuously into a circular buffer of
 *   CRSF_HAL_RX_BUFFER_SIZE bytes, \ref CRSF_Hal_Get_RxData copies the bytes
 *   received since its previous call (the write position of the buffer is
 *   read by Usart_Get_RxCount).
 * - RX pin gets a pull-up, so the line is idle while the other side is not
 *   connected or not initialized yet.
 * - End of transmission is reported by the transmission complete callback
 *   of the Usart module.
 */

/* ============================== INCLUDES ================================== */
#include "CRSF_Hal.h"                       /* Self include                   */
#include "CRSF_Hal_Port.h"                  /* Own port file include          */
#include "CRSF_Hal_Types.h"                 /* Module types definitions       */
#include "Usart_Port.h"                     /* Usart module of Mcal           */
#include "Gpio_Port.h"                      /* Pull-up of the RX pin          */
/* ============================== TYPEDEFS ================================== */

/* ======================== FORWARD DECLARATIONS ============================ */

static void CRSF_Hal_TxCompleteCallback( void );

/* ========================== SYMBOLIC CONSTANTS ============================ */

/* =============================== MACROS =================================== */

/* ========================== EXPORTED VARIABLES ============================ */

/* =========================== LOCAL VARIABLES ============================== */

/** Data handling configuration of the USART (stays valid while the USART runs) */
static usart_DataConfig_t crsfAppHal_DataConfig;

/** Circular reception buffer (written by DMA) */
static usart_RxData_t crsfAppHal_RxBuffer[ CRSF_HAL_RX_BUFFER_SIZE ];

/** Position of the next byte to be read from the reception buffer */
static usart_RxDataCnt_t crsfAppHal_RxReadIndex = 0u;

/** Status of the transmission (written by the transmission complete callback) */
static volatile crsf_TxStatus_t crsfAppHal_TxStatus = CRSF_TX_FINISHED;

/** USART initialized and reception running */
static crsf_FlagState_t crsfAppHal_InitState = CRSF_FLAG_INACTIVE;

/* ========================= EXPORTED FUNCTIONS ============================= */

/**
 * \brief Initializes the USART (8N1, full duplex) and starts continuous reception
 *
 * The function can be called again to change the baudrate.
 *
 * \param baudrate [in]: Baudrate in bit/s
 */
void CRSF_Hal_Init( crsf_Baudrate_t baudrate )
{
    usart_BusConfig_t    busConfig;
    usart_RequestState_t initState = USART_REQUEST_ERROR;

    crsfAppHal_InitState   = CRSF_FLAG_INACTIVE;
    crsfAppHal_RxReadIndex = 0u;
    crsfAppHal_TxStatus    = CRSF_TX_FINISHED;

    /* Running transfers of a previous initialization */
    (void)Usart_Set_TxStop( CRSF_HAL_USART_BUS );
    (void)Usart_Set_RxStop( CRSF_HAL_USART_BUS );

    crsfAppHal_DataConfig.TxMode             = USART_XFER_MODE_DMA;
    crsfAppHal_DataConfig.RxMode             = USART_XFER_MODE_DMA;
    crsfAppHal_DataConfig.RxBuffer           = crsfAppHal_RxBuffer;
    crsfAppHal_DataConfig.RxBufferSize       = CRSF_HAL_RX_BUFFER_SIZE;
    crsfAppHal_DataConfig.RxBufferMode       = USART_BUFFER_MODE_CIRCULAR;
    crsfAppHal_DataConfig.RxEndMode          = USART_RX_END_NONE;
    crsfAppHal_DataConfig.TxDmaPeriphId      = CRSF_HAL_TX_DMA_PERIPH;
    crsfAppHal_DataConfig.TxDmaChannelId     = CRSF_HAL_TX_DMA_CHANNEL;
    crsfAppHal_DataConfig.RxDmaPeriphId      = CRSF_HAL_RX_DMA_PERIPH;
    crsfAppHal_DataConfig.RxDmaChannelId     = CRSF_HAL_RX_DMA_CHANNEL;
    crsfAppHal_DataConfig.TxDmaPriority      = USART_DMA_PRIORITY_LOW;
    crsfAppHal_DataConfig.RxDmaPriority      = USART_DMA_PRIORITY_HIGH;
    crsfAppHal_DataConfig.IrqPriority        = CRSF_HAL_IRQ_PRIORITY;
    crsfAppHal_DataConfig.TxCompleteCallback = CRSF_Hal_TxCompleteCallback;
    crsfAppHal_DataConfig.RxHalfCallback     = USART_NULL_PTR;
    crsfAppHal_DataConfig.RxCompleteCallback = USART_NULL_PTR;
    crsfAppHal_DataConfig.RxEndCallback      = USART_NULL_PTR;
    crsfAppHal_DataConfig.ErrorCallback      = USART_NULL_PTR;

    initState = Usart_Get_DefaultConfig( &busConfig );

    if( USART_REQUEST_OK == initState )
    {
        busConfig.PeriphId     = CRSF_HAL_USART_BUS;
        busConfig.BaudRate     = baudrate;
        busConfig.DataWidth    = USART_DATA_WIDTH_8;
        busConfig.StopBits     = USART_STOP_BITS_1;
        busConfig.Parity       = USART_PARITY_NONE;
        busConfig.TransferMode = USART_TRANSFER_MODE_TX_RX;
        busConfig.HalfDuplex   = USART_HALF_DUPLEX_INACTIVE;
        busConfig.BusTxPin     = CRSF_HAL_TX_PIN;
        busConfig.BusRxPin     = CRSF_HAL_RX_PIN;
        busConfig.DataConfig   = &crsfAppHal_DataConfig;

        initState = Usart_Init( &busConfig );
    }
    else
    {
        /* Default configuration not available */
    }

    if( USART_REQUEST_OK == initState )
    {
        /* GPIO port and pin of the RX pin from its code of the Usart module */
        const gpio_PortId_t      rxPort    = (gpio_PortId_t)USART_BIT_MASK_DECODE_PORT( (uint32_t)CRSF_HAL_RX_PIN );
        const gpio_PinId_t       rxPin     = (gpio_PinId_t)USART_BIT_MASK_DECODE_PIN( (uint32_t)CRSF_HAL_RX_PIN );
        const gpio_RequestState_t pullState = Gpio_Set_PinPull( rxPort, rxPin, GPIO_PIN_PULL_UP );

        if( GPIO_REQUEST_OK == pullState )
        {
            initState = Usart_Set_RxStart( CRSF_HAL_USART_BUS );
        }
        else
        {
            initState = USART_REQUEST_ERROR;
        }
    }
    else
    {
        /* USART not initialized */
    }

    if( USART_REQUEST_OK == initState )
    {
        crsfAppHal_InitState = CRSF_FLAG_ACTIVE;
    }
    else
    {
        crsfAppHal_InitState = CRSF_FLAG_INACTIVE;
    }
}


/**
 * \brief Starts transmission of a frame
 *
 * \param buffer [in]: Frame (stays valid until the transmission is finished)
 * \param length [in]: Count of bytes
 *
 * A transmission that cannot be started is reported as finished, so the
 * transport layer does not wait for it.
 */
void CRSF_Hal_Set_TxStart( crsf_RawByte_t * const buffer, crsf_MsgLength_t length )
{
    usart_RequestState_t txState = USART_REQUEST_ERROR;

    crsfAppHal_TxStatus = CRSF_TX_ACTIVE;

    if( CRSF_FLAG_ACTIVE == crsfAppHal_InitState )
    {
        txState = Usart_Set_TxStart( CRSF_HAL_USART_BUS, buffer, length );
    }
    else
    {
        /* USART not initialized */
    }

    if( USART_REQUEST_OK != txState )
    {
        crsfAppHal_TxStatus = CRSF_TX_FINISHED;
    }
    else
    {
        /* Transmission is running */
    }
}


/**
 * \brief Returns status of the transmission started by \ref CRSF_Hal_Set_TxStart
 *
 * \return \ref CRSF_TX_FINISHED when the last byte was sent
 */
crsf_TxStatus_t CRSF_Hal_Get_TxStatus( void )
{
    return ( crsfAppHal_TxStatus );
}


/**
 * \brief Copies the bytes received since the previous call
 *
 * \param buffer    [out]: Destination
 * \param maxLength [in]: Maximal count of bytes
 *
 * \return Count of copied bytes (0 if nothing was received)
 */
crsf_MsgLength_t CRSF_Hal_Get_RxData( crsf_RawByte_t * const buffer, crsf_MsgLength_t maxLength )
{
    usart_RequestState_t rxState    = USART_REQUEST_ERROR;
    usart_RxDataCnt_t    writeIndex = 0u;
    crsf_MsgLength_t     readCount  = 0u;

    if( ( CRSF_FLAG_ACTIVE == crsfAppHal_InitState ) &&
        ( CRSF_NULL_PTR    != buffer               )    )
    {
        rxState = Usart_Get_RxCount( CRSF_HAL_USART_BUS, &writeIndex );
    }
    else
    {
        /* Reception not running */
    }

    if( USART_REQUEST_OK == rxState )
    {
        writeIndex = (usart_RxDataCnt_t)( writeIndex % CRSF_HAL_RX_BUFFER_SIZE );

        for( ;
             ( writeIndex != crsfAppHal_RxReadIndex ) &&
             ( maxLength  >  readCount              );
             readCount++ )
        {
            const usart_RxDataCnt_t nextIndex = crsfAppHal_RxReadIndex + 1u;

            buffer[ readCount ]    = crsfAppHal_RxBuffer[ crsfAppHal_RxReadIndex ];
            crsfAppHal_RxReadIndex = (usart_RxDataCnt_t)( nextIndex % CRSF_HAL_RX_BUFFER_SIZE );
        }
    }
    else
    {
        /* Write position not available */
    }

    return ( readCount );
}

/* =========================== LOCAL FUNCTIONS ============================== */

/** \brief Transmission complete callback of the Usart module (interrupt context) */
static void CRSF_Hal_TxCompleteCallback( void )
{
    crsfAppHal_TxStatus = CRSF_TX_FINISHED;
}

/* =========================== INTERRUPT HANDLERS =========================== */

/* ================================ TASKS =================================== */
