/**
 * \defgroup CRSFApp CRSFApp
 * \brief CRSF handler module - project side of CRSF middleware
 */

/**
 * \author Mr.Nobody
 * \file CRSFApp_Port.h
 * \ingroup CRSFApp
 * \brief Example of CRSF integration on flight controller side (C interface).
 */

#ifndef CRSFAPP_CRSFAPP_PORT_H
#define CRSFAPP_CRSFAPP_PORT_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================= INCLUDES =================================== */
#include "Crsf_Types.h"                     /* Module types definition        */
/* ======================== EXPORTED FUNCTIONS ============================== */

/** Configures CRSF stack (call once before the first task) */
void             CRSFApp_Init           ( void );

/** Cyclic task, recommended period 1 ms */
void             CRSFApp_Task           ( crsf_Time_t taskTimeMs );

/** Returns state of RC link (CRSF_LINK_LOST = failsafe) */
crsf_LinkState_t CRSFApp_Get_LinkState  ( void );

/** Returns pulse width of channel 0 - 15 in us */
int32_t          CRSFApp_Get_ChannelUs  ( uint8_t channelIndex );

/** Updates battery telemetry (voltage and current in 0.1 V / 0.1 A, capacity in mAh) */
void             CRSFApp_Set_Battery    ( int16_t voltageDv, int16_t currentDa, uint32_t capacityMah, uint8_t remainingPct );

#ifdef __cplusplus
}
#endif

#endif /* CRSFAPP_CRSFAPP_PORT_H */
