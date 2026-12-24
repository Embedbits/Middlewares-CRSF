/**
 * \author Mr.Nobody
 * \file CRSF_Prj_PhyUsart.hpp
 * \ingroup CRSF_App
 * \brief CRSF USART Physical Layer (PL) of the handler module header file.
 *
 * Internal part of the handler module: CRSF physical layer over the Hal of
 * the project (CRSF_Hal_Port.h, library CRSF_Hal_Lib in Bsp/Hal/CRSF_Hal).
 *
 */

#ifndef CRSF_PRJ_CRSF_PRJ_PHYUSART_HPP
#define CRSF_PRJ_CRSF_PRJ_PHYUSART_HPP
/* ============================= INCLUDES =================================== */
#include "Crsf_Phy_Port.hpp"                /* Physical layer interface       */
#include "Crsf_Phy_Types.h"                 /* Physical layer types           */
/* ============================= TYPEDEFS =================================== */

/* ========================= SYMBOLIC CONSTANTS ============================= */

/* ========================= EXPORTED MACROS ================================ */

/* ========================= EXPORTED VARIABLES ============================= */

/* ======================== EXPORTED FUNCTIONS ============================== */

namespace Crsf
{
    /** \brief CRSF physical layer over the USART Hal of the project */
    class UsartPhysicalLayer : public PhysicalLayer
    {
    public:
        UsartPhysicalLayer( void ) = default;

        void             Set_Transmission_Start  ( crsf_RawByte_t * const msgBuffer, crsf_MsgLength_t msgLen ) override;
        crsf_TxStatus_t  Get_Transmission_Status ( void )                                                      override;
        crsf_MsgLength_t Get_RxData              ( crsf_RawByte_t * const buffer, crsf_MsgLength_t maxLen )    override;
        void             Set_Baudrate            ( crsf_Baudrate_t baudrate )                                  override;
        void             PhyInit                 ( void )                                                      override;

    private:

        /** Baudrate applied by PhyInit */
        crsf_Baudrate_t busBaudrate = baudrateFullDuplex;
    };
} /* namespace Crsf */

#endif /* CRSF_PRJ_CRSF_PRJ_PHYUSART_HPP */
