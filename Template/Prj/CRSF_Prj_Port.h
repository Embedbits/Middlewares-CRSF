/**
 * \author Mr.Nobody
 * \file CRSF_Prj_Port.h
 * \ingroup CRSF_Prj
 * \brief CRSF handler module public functionality (C interface of the CRSF
 *        integration on flight controller side).
 *
 * This file contains all available public functionality, any other files shall
 * not used outside of the module.
 *
 */

#ifndef CRSF_PRJ_CRSF_PRJ_PORT_H
#define CRSF_PRJ_CRSF_PRJ_PORT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================== INCLUDES ================================== */
#include "CRSF_Prj_Types.h"                 /* Module types definition        */
/* ============================== TYPEDEFS ================================== */

/* ========================== SYMBOLIC CONSTANTS ============================ */

/* ========================== EXPORTED MACROS =============================== */

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */

void             CRSF_Prj_Init           ( void );
void             CRSF_Prj_Task           ( crsf_Time_t taskTimeMs );

crsf_LinkState_t CRSF_Prj_Get_LinkState  ( void );
crsf_PulseUs_t   CRSF_Prj_Get_ChannelUs  ( crsf_ChannelIndex_t channelIndex );

void             CRSF_Prj_Set_Battery    ( crsf_Voltage_t voltageDv,
                                          crsf_Current_t currentDa,
                                          crsf_CapacityUsed_t capacityMah,
                                          crsf_BatteryRemaining_t remainingPct );

#ifdef __cplusplus
}
#endif

#endif /* CRSF_PRJ_CRSF_PRJ_PORT_H */
