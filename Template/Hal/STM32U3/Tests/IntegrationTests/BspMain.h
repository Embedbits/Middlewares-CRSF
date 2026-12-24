/**
 * \author Mr.Nobody
 * \file BspMain.h
 * \ingroup CRSF_Hal
 * \brief Entry point of CRSF_Hal integration test firmware (called by StartUp).
 *
 * StartUp calls BspMain() and gets this header through the interface library
 * BspMain_Lib (created by Tests/IntegrationTests/CMakeLists.txt). BspMain() is
 * implemented by ItTarget_CRSF_Hal.c.
 */

#ifndef CRSF_HAL_ITTEST_BSPMAIN_H
#define CRSF_HAL_ITTEST_BSPMAIN_H

#ifdef __cplusplus
 extern "C" {
#endif /* __cplusplus */

/* ======================== EXPORTED FUNCTIONS ============================== */

void BspMain( void );

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CRSF_HAL_ITTEST_BSPMAIN_H */
