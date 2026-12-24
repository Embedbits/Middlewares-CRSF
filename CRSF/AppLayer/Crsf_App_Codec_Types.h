/**
 * \defgroup Crsf_App_Codec Crsf_App_Codec
 * \ingroup Crsf
 * \brief CRSF payload encoding and decoding module
 */

/**
 * \author Mr.Nobody
 * \file Crsf_App_Codec_Types.h
 * \ingroup Crsf_App_Codec
 * \brief CRSF payload encoding and decoding module global types definition
 *
 * This file contains the types definitions used across the module and are
 * available for other modules through Port file - decoded payloads of all
 * broadcast frames and types of their fields. The file is C compatible, so it
 * can be included also by C modules (eg. application data callbacks).
 *
 * Payload structures contain raw protocol values (units are described at each
 * field), conversions are done by the application.
 *
 */

#ifndef APPLAYER_CRSF_APP_CODEC_TYPES_H
#define APPLAYER_CRSF_APP_CODEC_TYPES_H
/* ============================== INCLUDES ================================== */
#include "Crsf_Types.h"                     /* Common types of CRSF modules   */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/** Count of channels in RC channels packed frame */
#define CRSF_RC_CHANNELS_CNT                                 ( 16u )

/** Count of bits of one channel in RC channels packed frame */
#define CRSF_RC_CHANNEL_BITS                                 ( 11u )

/** Maximal raw value of RC channel (11 bits) */
#define CRSF_RC_CHANNEL_VALUE_MAX                            ( 0x07FFu )

/** Raw value of RC channel center (1500 us) */
#define CRSF_RC_CHANNEL_VALUE_CENTER                         ( 992u )

/** Size of buffer for null-terminated string carried in one frame (flight mode) */
#define CRSF_STRING_MAX_LEN                                  ( CRSF_PAYLOAD_MAX_LEN )

/** Count of characters of ESP_NOW lap time fields */
#define CRSF_ESP_NOW_LAP_TIME_LEN                            ( 15u )

/** Count of characters of ESP_NOW free text field */
#define CRSF_ESP_NOW_FREE_TEXT_LEN                           ( 20u )

/** Sub-type of remote related frame (\ref CRSF_FRAMETYPE_REMOTE): timing correction ("CRSFshot") */
#define CRSF_REMOTE_SUBTYPE_TIMING_CORRECTION                ( 0x10u )

/* ========================== EXPORTED MACROS =============================== */

/* ============================== TYPEDEFS ================================== */

/** \brief Raw 16 bit value as stored in payload (big endian on the bus) */
typedef uint16_t crsf_RawWord16_t;


/** \brief Raw 32 bit value as stored in payload (big endian on the bus, 24 bit values in the low bits) */
typedef uint32_t crsf_RawWord32_t;


/** \brief RC channel pulse width
 * - Range: 0 - 4 294 967 295 us
 * - Step size: 1 us
 * - Offset: 0 us
 */
typedef uint32_t crsf_PulseUs_t;


/**
 * \brief Altitude above start point
 * - Range: 0 - 4 294 967 295 dm
 * - Step size: 1 dm
 * - Offset: 2 147 483 648 dm
 */
typedef uint32_t crsf_AltitudeDm_t;


/**
 * \brief GPS coordinate (latitude or longitude)
 * - Range: 0 - 4 294 967 295 (degree / 10 000 000)
 * - Step size: 1 (degree / 10 000 000)
 * - Offset: 2 147 483 648 (degree / 10 000 000)
 */
typedef uint32_t crsf_Coordinate_t;


/** \brief GPS ground speed
 * - Range: 0 - 65 535 (km/h / 10)
 * - Step size: 1 (km/h / 10)
 * - Offset: 0 (km/h / 10)
 */
typedef uint16_t crsf_GroundSpeed_t;


/** \brief Heading
 * - Range: 0 - 65 535 (degree / 100)
 * - Step size: 1 (degree / 100)
 * - Offset: 0 (degree / 100)
 */
typedef uint16_t crsf_Heading_t;


/** \brief GPS altitude
 * - Range: 0 - 65 535 m
 * - Step size: 1 m
 * - Offset: 1 000 m
 */
typedef uint16_t crsf_GpsAltitude_t;


/** \brief Count of satellites in view */
typedef uint8_t crsf_SatelliteCount_t;


/** \brief Year of GPS time (positive, no offset) */
typedef uint16_t crsf_Year_t;


/** \brief Field of GPS date or time (month, day, hour, minute or second) */
typedef uint8_t crsf_GpsTimeField_t;


/** \brief Millisecond of GPS time */
typedef uint16_t crsf_Millisecond_t;


/** \brief GPS fix quality */
typedef uint8_t crsf_GpsFixType_t;


/**
 * \brief Speed (north, east or up, positive direction)
 * - Range: 0 - 65 535 cm/s
 * - Step size: 1 cm/s
 * - Offset: 32 768 cm/s
 */
typedef uint16_t crsf_Speed_t;


/**
 * \brief Accuracy (horizontal position, vertical position or horizontal speed)
 * - Range: 0 - 65 535
 * - Step size: 1
 * - Offset: 32 768
 */
typedef uint16_t crsf_Accuracy_t;


/**
 * \brief Heading accuracy
 * - Range: 0 - 65 535 (0.1 degree)
 * - Step size: 1 (0.1 degree)
 * - Offset: 32 768 (0.1 degree)
 */
typedef uint16_t crsf_HeadingAcc_t;


/**
 * \brief Height above GPS ellipsoid
 * - Range: 0 - 65 535 m
 * - Step size: 1 m
 * - Offset: 32 768 m
 */
typedef uint16_t crsf_AltEllipsoid_t;


/** \brief Reserved field of GPS extended frame */
typedef uint8_t crsf_Reserved_t;


/** \brief Dilution of precision
 * - Range: 0 - 255 (0.1)
 * - Step size: 1 (0.1)
 * - Offset: 0 (0.1)
 */
typedef uint8_t crsf_Dop_t;


/**
 * \brief Battery voltage (raw)
 * - Range: 0 - 65 535 (0.1 V)
 * - Step size: 1 (0.1 V)
 * - Offset: 32 768 (0.1 V)
 */
typedef uint16_t crsf_Voltage_t;


/**
 * \brief Battery current (raw)
 * - Range: 0 - 65 535 (0.1 A)
 * - Step size: 1 (0.1 A)
 * - Offset: 32 768 (0.1 A)
 */
typedef uint16_t crsf_Current_t;


/** \brief Battery capacity used, 24 bits on bus
 * - Range: 0 - 16 777 215 mAh
 * - Step size: 1 mAh
 * - Offset: 0 mAh
 */
typedef uint32_t crsf_CapacityUsed_t;


/** \brief Battery remaining
 * - Range: 0 - 255 %
 * - Step size: 1 %
 * - Offset: 0 %
 */
typedef uint8_t crsf_BatteryRemaining_t;


/** \brief Altitude above start point (packed) */
typedef uint16_t crsf_AltitudePacked_t;


/**
 * \brief Vertical speed (logarithmic, packed)
 * - Range: 0 - 255
 * - Step size: 1
 * - Offset: 128
 */
typedef uint8_t crsf_VerticalSpeedPacked_t;


/** \brief Origin device address as sent in heartbeat frame (positive, no offset) */
typedef uint16_t crsf_HeartbeatOrigin_t;


/** \brief Origin device address */
typedef uint8_t crsf_OriginAddress_t;


/** \brief VTX power
 * - Range: 0 - 255 dBm
 * - Step size: 1 dBm
 * - Offset: 0 dBm
 */
typedef uint8_t crsf_VtxPowerDbm_t;


/** \brief VTX frequency
 * - Range: 0 - 65 535 MHz
 * - Step size: 1 MHz
 * - Offset: 0 MHz
 */
typedef uint16_t crsf_VtxFrequencyMhz_t;


/** \brief VTX pit mode state */
typedef uint8_t crsf_VtxPitMode_t;


/** \brief VTX pit mode control (0 = Off, 1 = On, 2 = Switch, 3 = Failsafe) */
typedef uint8_t crsf_VtxPitModeControl_t;


/** \brief VTX pit mode switch channel */
typedef uint8_t crsf_VtxPitModeSwitch_t;


/** \brief Number of currently best antenna */
typedef uint8_t crsf_ActiveAntenna_t;


/** \brief RF profile (0 = 4 fps, 1 = 50, 2 = 150) */
typedef uint8_t crsf_RfProfile_t;


/** \brief Uplink RF power (enumeration) */
typedef uint8_t crsf_UplinkRfPower_t;


/** \brief Raw RC channel value (11 bits) */
typedef uint16_t crsf_RcChannelValue_t;


/** \brief Index of RC channel */
typedef uint8_t crsf_ChannelIndex_t;


/** \brief RSSI
 * - Range: 0 - 255 (dBm * -1)
 * - Step size: 1 (dBm * -1)
 * - Offset: 0 (dBm * -1)
 */
typedef uint8_t crsf_RssiDb_t;


/** \brief RSSI
 * - Range: 0 - 255 %
 * - Step size: 1 %
 * - Offset: 0 %
 */
typedef uint8_t crsf_RssiPercent_t;


/** \brief Package success rate
 * - Range: 0 - 255 %
 * - Step size: 1 %
 * - Offset: 0 %
 */
typedef uint8_t crsf_LinkQuality_t;


/**
 * \brief SNR
 * - Range: 0 - 255 dB
 * - Step size: 1 dB
 * - Offset: 128 dB
 */
typedef uint8_t crsf_Snr_t;


/** \brief RF power
 * - Range: 0 - 255 dBm
 * - Step size: 1 dBm
 * - Offset: 0 dBm
 */
typedef uint8_t crsf_RfPowerDb_t;


/** \brief RF frames per second
 * - Range: 0 - 255 (fps / 10)
 * - Step size: 1 (fps / 10)
 * - Offset: 0 (fps / 10)
 */
typedef uint8_t crsf_Fps_t;


/** \brief Angle (pitch, roll or yaw)
 * - Range: 0 - 65 535 (100 micro-Rad)
 * - Step size: 1 (100 micro-Rad)
 * - Offset: 32 768 (100 micro-Rad)
 */
typedef uint16_t crsf_Angle_t;


/**
 * \brief Airspeed (raw unit)
 * - Range: 0 - 65 535
 * - Step size: 1
 * - Offset: 32 768
 */
typedef uint16_t crsf_Airspeed_t;


/** \brief MAVLink mode flags (MAV_MODE_FLAG), single bits combined into crsf_MavBaseMode_t */
typedef enum
{
    CRSF_MAV_MODE_FLAG_CUSTOM_MODE_ENABLED    = 1u,   /**< 0b00000001 */
    CRSF_MAV_MODE_FLAG_TEST_ENABLED           = 2u,   /**< 0b00000010 */
    CRSF_MAV_MODE_FLAG_AUTO_ENABLED           = 4u,   /**< 0b00000100 */
    CRSF_MAV_MODE_FLAG_GUIDED_ENABLED         = 8u,   /**< 0b00001000 */
    CRSF_MAV_MODE_FLAG_STABILIZE_ENABLED      = 16u,  /**< 0b00010000 */
    CRSF_MAV_MODE_FLAG_HIL_ENABLED            = 32u,  /**< 0b00100000 */
    CRSF_MAV_MODE_FLAG_MANUAL_INPUT_ENABLED   = 64u,  /**< 0b01000000 */
    CRSF_MAV_MODE_FLAG_SAFETY_ARMED           = 128u  /**< 0b10000000 */
}   crsf_MavModeFlag_t;


/** \brief Vehicle mode flags (combination of crsf_MavModeFlag_t) */
typedef uint8_t crsf_MavBaseMode_t;


/** \brief Autopilot specific flags */
typedef uint32_t crsf_MavCustomMode_t;


/** \brief FC type (MAV_AUTOPILOT) */
typedef enum
{
    CRSF_MAV_AUTOPILOT_GENERIC                                      = 0u,
    CRSF_MAV_AUTOPILOT_RESERVED                                     = 1u,
    CRSF_MAV_AUTOPILOT_SLUGS                                        = 2u,
    CRSF_MAV_AUTOPILOT_ARDUPILOTMEGA                                = 3u,
    CRSF_MAV_AUTOPILOT_OPENPILOT                                    = 4u,
    CRSF_MAV_AUTOPILOT_GENERIC_WAYPOINTS_ONLY                       = 5u,
    CRSF_MAV_AUTOPILOT_GENERIC_WAYPOINTS_AND_SIMPLE_NAVIGATION_ONLY = 6u,
    CRSF_MAV_AUTOPILOT_GENERIC_MISSION_FULL                         = 7u,
    CRSF_MAV_AUTOPILOT_INVALID                                      = 8u,
    CRSF_MAV_AUTOPILOT_PPZ                                          = 9u,
    CRSF_MAV_AUTOPILOT_UDB                                          = 10u,
    CRSF_MAV_AUTOPILOT_FP                                           = 11u,
    CRSF_MAV_AUTOPILOT_PX4                                          = 12u,
    CRSF_MAV_AUTOPILOT_SMACCMPILOT                                  = 13u,
    CRSF_MAV_AUTOPILOT_AUTOQUAD                                     = 14u,
    CRSF_MAV_AUTOPILOT_ARMAZILA                                     = 15u,
    CRSF_MAV_AUTOPILOT_AEROB                                        = 16u,
    CRSF_MAV_AUTOPILOT_ASLUAV                                       = 17u,
    CRSF_MAV_AUTOPILOT_SMARTAP                                      = 18u,
    CRSF_MAV_AUTOPILOT_AIRRAILS                                     = 19u,
    CRSF_MAV_AUTOPILOT_REFLEX                                       = 20u,
    CRSF_MAV_AUTOPILOT_FLIX                                         = 21u,
    CRSF_MAV_AUTOPILOT_BETAFLIGHT                                   = 22u
}   crsf_MavAutopilotType_t;


/** \brief Vehicle type (MAV_TYPE) */
typedef enum
{
    CRSF_MAV_TYPE_GENERIC                   = 0u,
    CRSF_MAV_TYPE_FIXED_WING                = 1u,
    CRSF_MAV_TYPE_QUADROTOR                 = 2u,
    CRSF_MAV_TYPE_COAXIAL                   = 3u,
    CRSF_MAV_TYPE_HELICOPTER                = 4u,
    CRSF_MAV_TYPE_ANTENNA_TRACKER           = 5u,
    CRSF_MAV_TYPE_GCS                       = 6u,
    CRSF_MAV_TYPE_AIRSHIP                   = 7u,
    CRSF_MAV_TYPE_FREE_BALLOON              = 8u,
    CRSF_MAV_TYPE_ROCKET                    = 9u,
    CRSF_MAV_TYPE_GROUND_ROVER              = 10u,
    CRSF_MAV_TYPE_SURFACE_BOAT              = 11u,
    CRSF_MAV_TYPE_SUBMARINE                 = 12u,
    CRSF_MAV_TYPE_HEXAROTOR                 = 13u,
    CRSF_MAV_TYPE_OCTOROTOR                 = 14u,
    CRSF_MAV_TYPE_TRICOPTER                 = 15u,
    CRSF_MAV_TYPE_FLAPPING_WING             = 16u,
    CRSF_MAV_TYPE_KITE                      = 17u,
    CRSF_MAV_TYPE_ONBOARD_CONTROLLER        = 18u,
    CRSF_MAV_TYPE_VTOL_TAILSITTER_DUOROTOR  = 19u,
    CRSF_MAV_TYPE_VTOL_TAILSITTER_QUADROTOR = 20u,
    CRSF_MAV_TYPE_VTOL_TILTROTOR            = 21u,
    CRSF_MAV_TYPE_VTOL_FIXEDROTOR           = 22u,
    CRSF_MAV_TYPE_VTOL_TAILSITTER           = 23u,
    CRSF_MAV_TYPE_VTOL_TILTWING             = 24u,
    CRSF_MAV_TYPE_VTOL_RESERVED5            = 25u,
    CRSF_MAV_TYPE_GIMBAL                    = 26u,
    CRSF_MAV_TYPE_ADSB                      = 27u,
    CRSF_MAV_TYPE_PARAFOIL                  = 28u,
    CRSF_MAV_TYPE_DODECAROTOR               = 29u,
    CRSF_MAV_TYPE_CAMERA                    = 30u,
    CRSF_MAV_TYPE_CHARGING_STATION          = 31u,
    CRSF_MAV_TYPE_FLARM                     = 32u,
    CRSF_MAV_TYPE_SERVO                     = 33u,
    CRSF_MAV_TYPE_ODID                      = 34u,
    CRSF_MAV_TYPE_DECAROTOR                 = 35u,
    CRSF_MAV_TYPE_BATTERY                   = 36u,
    CRSF_MAV_TYPE_PARACHUTE                 = 37u,
    CRSF_MAV_TYPE_LOG                       = 38u,
    CRSF_MAV_TYPE_OSD                       = 39u,
    CRSF_MAV_TYPE_IMU                       = 40u,
    CRSF_MAV_TYPE_GPS                       = 41u,
    CRSF_MAV_TYPE_WINCH                     = 42u,
    CRSF_MAV_TYPE_GENERIC_MULTIROTOR        = 43u,
    CRSF_MAV_TYPE_ILLUMINATOR               = 44u,
    CRSF_MAV_TYPE_SPACECRAFT_ORBITER        = 45u,
    CRSF_MAV_TYPE_GROUND_QUADRUPED          = 46u,
    CRSF_MAV_TYPE_VTOL_GYRODYNE             = 47u,
    CRSF_MAV_TYPE_GRIPPER                   = 48u,
    CRSF_MAV_TYPE_RADIO                     = 49u
}   crsf_MavVehicleType_t;


/**
 * \brief Timing offset, positive = data came too early
 * - Range: 0 - 429 496 729 500 ns
 * - Step size: 100 ns
 * - Offset: 214 748 364 800 ns
 */
typedef uint32_t crsf_TimingOffset_t;


/** \brief ESP_NOW seat position of the pilot */
typedef uint8_t crsf_SeatPosition_t;


/** \brief ESP_NOW current lap of the pilot */
typedef uint8_t crsf_CurrentLap_t;


/** \brief Timing correction update interval
 * - Range: 0 - 429 496 729 500 ns
 * - Step size: 100 ns
 * - Offset: 0 ns
 */
typedef uint32_t crsf_UpdateInterval_t;


/** \brief MAV_SYS_STATUS_SENSOR bitmap */
typedef uint32_t crsf_SensorBitmap_t;

/* ---------------------------- Frame payloads ------------------------------ */


/** \brief 0x02 GPS */
typedef struct
{
    crsf_Coordinate_t     Latitude;    /**< Degree / 10 000 000                 */
    crsf_Coordinate_t     Longitude;   /**< Degree / 10 000 000                 */
    crsf_GroundSpeed_t    GroundSpeed; /**< km/h / 10 (unit 0.1 km/h)           */
    crsf_Heading_t        Heading;     /**< Degree / 100                        */
    crsf_GpsAltitude_t    Altitude;    /**< Meter, offset 1000 m                */
    crsf_SatelliteCount_t Satellites;  /**< Count of satellites in view         */
}   crsf_Gps_t;


/** \brief 0x03 GPS time */
typedef struct
{
    crsf_Year_t         Year;        /**< Year        */
    crsf_GpsTimeField_t Month;       /**< Month       */
    crsf_GpsTimeField_t Day;         /**< Day         */
    crsf_GpsTimeField_t Hour;        /**< Hour        */
    crsf_GpsTimeField_t Minute;      /**< Minute      */
    crsf_GpsTimeField_t Second;      /**< Second      */
    crsf_Millisecond_t  Millisecond; /**< Millisecond */
}   crsf_GpsTime_t;


/** \brief 0x06 GPS extended */
typedef struct
{
    crsf_GpsFixType_t   FixType;      /**< Current GPS fix quality                   */
    crsf_Speed_t        NSpeed;       /**< Northward speed [cm/s] (north = positive) */
    crsf_Speed_t        ESpeed;       /**< Eastward speed [cm/s] (east = positive)   */
    crsf_Speed_t        VSpeed;       /**< Vertical speed [cm/s] (up = positive)     */
    crsf_Accuracy_t     HSpeedAcc;    /**< Horizontal speed accuracy [cm/s]          */
    crsf_HeadingAcc_t   TrackAcc;     /**< Heading accuracy [0.1 degree]             */
    crsf_AltEllipsoid_t AltEllipsoid; /**< Height above GPS ellipsoid [m]            */
    crsf_Accuracy_t     HAcc;         /**< Horizontal accuracy [cm]                  */
    crsf_Accuracy_t     VAcc;         /**< Vertical accuracy [cm]                    */
    crsf_Reserved_t     Reserved;     /**< Reserved                                  */
    crsf_Dop_t          HDop;         /**< Horizontal dilution of precision [0.1]    */
    crsf_Dop_t          VDop;         /**< Vertical dilution of precision [0.1]      */
}   crsf_GpsExtended_t;


/** \brief 0x07 Vario sensor */
typedef struct
{
    crsf_Speed_t VSpeed; /**< Vertical speed [cm/s] */
}   crsf_Vario_t;


/**
 * \brief 0x08 Battery sensor
 *
 * Specification defines voltage LSB 10 uV and current LSB 10 uA, common
 * implementations (Betaflight, EdgeTX) use 0.1 V and 0.1 A.
 */
typedef struct
{
    crsf_Voltage_t          Voltage;      /**< Voltage                                */
    crsf_Current_t          Current;      /**< Current                                */
    crsf_CapacityUsed_t     CapacityUsed; /**< Capacity used [mAh], 24 bits on bus    */
    crsf_BatteryRemaining_t Remaining;    /**< Battery remaining [%]                  */
}   crsf_Battery_t;


/** \brief 0x09 Barometric altitude and vertical speed (packed, see Crsf::Codec) */
typedef struct
{
    crsf_AltitudePacked_t      AltitudePacked;      /**< Altitude above start point (packed)     */
    crsf_VerticalSpeedPacked_t VerticalSpeedPacked; /**< Vertical speed (logarithmic, packed)    */
}   crsf_BaroAltitude_t;


/** \brief 0x0B Heartbeat */
typedef struct
{
    crsf_HeartbeatOrigin_t OriginAddress; /**< Origin device address */
}   crsf_Heartbeat_t;


/** \brief 0x10 VTX telemetry */
typedef struct
{
    crsf_OriginAddress_t     OriginAddress;  /**< Origin device address                         */
    crsf_VtxPowerDbm_t       PowerDbm;       /**< VTX power [dBm]                               */
    crsf_VtxFrequencyMhz_t   FrequencyMhz;   /**< VTX frequency [MHz]                           */
    crsf_VtxPitMode_t        PitMode;        /**< 0 = Off, 1 = On (bit 0)                       */
    crsf_VtxPitModeControl_t PitModeControl; /**< 0 = Off, 1 = On, 2 = Switch, 3 = Failsafe     */
    crsf_VtxPitModeSwitch_t  PitModeSwitch;  /**< 0 = Ch5, 1 = Ch5 Inv, ... , 15 = Ch12 Inv     */
}   crsf_VtxTelemetry_t;


/** \brief 0x14 Link statistics (uplink = ground to UAV) */
typedef struct
{
    crsf_RssiDb_t        UpRssiAnt1;      /**< Uplink RSSI antenna 1 [dBm * -1]          */
    crsf_RssiDb_t        UpRssiAnt2;      /**< Uplink RSSI antenna 2 [dBm * -1]          */
    crsf_LinkQuality_t   UpLinkQuality;   /**< Uplink package success rate [%]           */
    crsf_Snr_t           UpSnr;           /**< Uplink SNR [dB]                           */
    crsf_ActiveAntenna_t ActiveAntenna;   /**< Number of currently best antenna          */
    crsf_RfProfile_t     RfProfile;       /**< RF profile (0 = 4 fps, 1 = 50, 2 = 150)   */
    crsf_UplinkRfPower_t UpRfPower;       /**< Uplink RF power (enumeration)             */
    crsf_RssiDb_t        DownRssi;        /**< Downlink RSSI [dBm * -1]                  */
    crsf_LinkQuality_t   DownLinkQuality; /**< Downlink package success rate [%]         */
    crsf_Snr_t           DownSnr;         /**< Downlink SNR [dB]                         */
}   crsf_LinkStatistics_t;


/** \brief 0x16 RC channels packed (raw 11 bit values, center 992 = 1500 us) */
typedef struct
{
    crsf_RcChannelValue_t Channels[ CRSF_RC_CHANNELS_CNT ]; /**< Raw channel values [0 - 2047] */
}   crsf_RcChannels_t;


/** \brief 0x1C Link statistics RX */
typedef struct
{
    crsf_RssiDb_t      RssiDb;      /**< RSSI [dBm * -1]                 */
    crsf_RssiPercent_t RssiPercent; /**< RSSI [%]                        */
    crsf_LinkQuality_t LinkQuality; /**< Package success rate [%]        */
    crsf_Snr_t         Snr;         /**< SNR [dB]                        */
    crsf_RfPowerDb_t   RfPowerDb;   /**< RF power [dBm]                  */
}   crsf_LinkStatisticsRx_t;


/** \brief 0x1D Link statistics TX */
typedef struct
{
    crsf_RssiDb_t      RssiDb;      /**< RSSI [dBm * -1]                 */
    crsf_RssiPercent_t RssiPercent; /**< RSSI [%]                        */
    crsf_LinkQuality_t LinkQuality; /**< Package success rate [%]        */
    crsf_Snr_t         Snr;         /**< SNR [dB]                        */
    crsf_RfPowerDb_t   RfPowerDb;   /**< RF power [dBm]                  */
    crsf_Fps_t         Fps;         /**< RF frames per second [fps / 10] */
}   crsf_LinkStatisticsTx_t;


/** \brief 0x1E Attitude (angles in range -180 ... +180 degree) */
typedef struct
{
    crsf_Angle_t Pitch; /**< Pitch angle [100 urad] */
    crsf_Angle_t Roll;  /**< Roll angle [100 urad]  */
    crsf_Angle_t Yaw;   /**< Yaw angle [100 urad]   */
}   crsf_Attitude_t;


/** \brief 0x1F MAVLink FC */
typedef struct
{
    crsf_Airspeed_t         Airspeed;      /**< Airspeed                                   */
    crsf_MavBaseMode_t      BaseMode;      /**< Vehicle mode flags (MAV_MODE_FLAG)         */
    crsf_MavCustomMode_t    CustomMode;    /**< Autopilot specific flags                   */
    crsf_MavAutopilotType_t AutopilotType; /**< FC type (MAV_AUTOPILOT)                    */
    crsf_MavVehicleType_t   FirmwareType;  /**< Vehicle type (MAV_TYPE)                    */
}   crsf_MavLinkFc_t;


/** \brief 0x21 Flight mode */
typedef struct
{
    crsf_Text_t Name[ CRSF_STRING_MAX_LEN ]; /**< Null-terminated flight mode name */
}   crsf_FlightMode_t;


/** \brief 0x22 ESP_NOW messages (text fields are not null-terminated) */
typedef struct
{
    crsf_SeatPosition_t SeatPosition;                           /**< VAL1 - seat position of the pilot */
    crsf_CurrentLap_t   CurrentLap;                             /**< VAL2 - current pilot's lap        */
    crsf_Text_t         LapTime1[ CRSF_ESP_NOW_LAP_TIME_LEN ];  /**< VAL3 - lap time current / split   */
    crsf_Text_t         LapTime2[ CRSF_ESP_NOW_LAP_TIME_LEN ];  /**< VAL4 - lap time current / split   */
    crsf_Text_t         FreeText[ CRSF_ESP_NOW_FREE_TEXT_LEN ]; /**< Free text at bottom of the screen */
}   crsf_EspNow_t;


/** \brief 0x3A.0x10 Timing correction ("CRSFshot", RC-sync) */
typedef struct
{
    crsf_UpdateInterval_t UpdateInterval; /**< Update interval [100 ns]                                  */
    crsf_TimingOffset_t   Offset;         /**< Offset [100 ns], positive = data came too early           */
}   crsf_TimingCorrection_t;


/** \brief 0xAC MAVLink system status sensor */
typedef struct
{
    crsf_SensorBitmap_t SensorPresent; /**< MAV_SYS_STATUS_SENSOR present bitmap */
    crsf_SensorBitmap_t SensorEnabled; /**< MAV_SYS_STATUS_SENSOR enabled bitmap */
    crsf_SensorBitmap_t SensorHealth;  /**< MAV_SYS_STATUS_SENSOR health bitmap  */
}   crsf_MavLinkSysStatus_t;

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */


#endif /* APPLAYER_CRSF_APP_CODEC_TYPES_H */
