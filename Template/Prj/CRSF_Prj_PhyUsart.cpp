/**
 * \author Mr.Nobody
 * \file CRSF_Prj_PhyUsart.cpp
 * \ingroup CRSFApp
 * \brief CRSF USART Physical Layer (PL) of the handler module over the Hal of the project.
 */

/* ============================= INCLUDES =================================== */
#include "CRSF_Prj_PhyUsart.hpp"            /* Self include                   */
#include "CRSF_Hal_Port.h"                  /* Hal of the project             */
/* ============================= TYPEDEFS =================================== */

/* ======================= FORWARD DECLARATIONS ============================= */

/* ========================= SYMBOLIC CONSTANTS ============================= */

/* ============================== MACROS ==================================== */

/* ========================= EXPORTED VARIABLES ============================= */

/* ========================== LOCAL VARIABLES =============================== */

/* ======================== EXPORTED FUNCTIONS ============================== */

/**
 * \brief Starts transmission of a frame
 *
 * \param msgBuffer [in]: Frame (stays valid until the transmission is finished)
 * \param msgLen    [in]: Count of bytes
 */
void Crsf::UsartPhysicalLayer::Set_Transmission_Start( crsf_RawByte_t * const msgBuffer, crsf_MsgLength_t msgLen )
{
    CRSF_Hal_Set_TxStart( msgBuffer, msgLen );
}


/** \brief Returns status of the transmission */
crsf_TxStatus_t Crsf::UsartPhysicalLayer::Get_Transmission_Status( void )
{
    return ( CRSF_Hal_Get_TxStatus() );
}


/**
 * \brief Reads received bytes
 *
 * \param buffer [out]: Destination
 * \param maxLen [in]: Maximal count of bytes
 *
 * \return Count of copied bytes
 */
crsf_MsgLength_t Crsf::UsartPhysicalLayer::Get_RxData( crsf_RawByte_t * const buffer, crsf_MsgLength_t maxLen )
{
    return ( CRSF_Hal_Get_RxData( buffer, maxLen ) );
}


/**
 * \brief Configures baudrate, applied by the next \ref PhyInit
 *
 * \param baudrate [in]: Baudrate in bit/s
 */
void Crsf::UsartPhysicalLayer::Set_Baudrate( crsf_Baudrate_t baudrate )
{
    busBaudrate = baudrate;
}


/** \brief Initializes the USART of the Hal and starts reception */
void Crsf::UsartPhysicalLayer::PhyInit( void )
{
    CRSF_Hal_Init( busBaudrate );
}

/* ========================== LOCAL FUNCTIONS =============================== */

/* =============================== TASKS ==================================== */
