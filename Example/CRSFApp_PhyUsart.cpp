/**
 * \author Mr.Nobody
 * \file CRSFApp_PhyUsart.cpp
 * \ingroup CRSFApp
 * \brief Example CRSF USART Physical Layer (PL) over CRSFApp_Hal.h.
 */

/* ============================= INCLUDES =================================== */
#include "CRSFApp_PhyUsart.hpp"             /* Self include                   */
#include "CRSFApp_Hal.h"                    /* Hardware interface             */
/* ======================== EXPORTED FUNCTIONS ============================== */

void Crsf::UsartPhysicalLayer::Set_Transmission_Start( const uint8_t *msgBuffer, crsf_MsgLength_t msgLen )
{
    CRSFApp_Hal_StartTransmit( msgBuffer, msgLen );
}


crsf_TxStatus_t Crsf::UsartPhysicalLayer::Get_Transmission_Status( void )
{
    return ( CRSFApp_Hal_Get_TxStatus() );
}


crsf_MsgLength_t Crsf::UsartPhysicalLayer::Get_RxData( uint8_t *buffer, crsf_MsgLength_t maxLen )
{
    return ( CRSFApp_Hal_Read( buffer, maxLen ) );
}


void Crsf::UsartPhysicalLayer::Set_Baudrate( crsf_Baudrate_t baudrate )
{
    busBaudrate = baudrate;
}


void Crsf::UsartPhysicalLayer::PhyInit( void )
{
    CRSFApp_Hal_Init( busBaudrate );
}
