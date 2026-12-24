/**
 * \defgroup Crsf_App_Params Crsf_App_Params
 * \ingroup Crsf
 * \brief CRSF device parameters module (0x28 - 0x2D)
 */

/**
 * \author Mr.Nobody
 * \file Crsf_App_Params_Types.h
 * \ingroup Crsf_App_Params
 * \brief CRSF device parameters module global types definition
 *
 * This file contains the types definitions used across the module and are
 * available for other modules through Port file.
 *
 */

#ifndef APPLAYER_CRSF_APP_PARAMS_TYPES_H
#define APPLAYER_CRSF_APP_PARAMS_TYPES_H
/* ============================== INCLUDES ================================== */
#include "Crsf_Types.h"                     /* Common types of CRSF modules   */
/* ========================== SYMBOLIC CONSTANTS ============================ */

/** \brief Offset of \ref crsf_ParamNumericValue_t (value 0) */
#define CRSF_PARAM_VALUE_OFFSET ( 0x80000000u )

/* ========================== EXPORTED MACROS =============================== */

/* ------------------------ Parameter configuration ------------------------- */

/** FLOAT parameter (value = Number / 10^decimalPoint) */
#define CRSF_PARAM_FLOAT_ITEM( parent, name, getter, setter, min, max, def, decimalPoint, step, unit ) \
    {                                                                                                \
        ( parent ),                                                                                  \
        CRSF_PARAM_FLOAT,                                                                            \
        ( name ),                                                                                    \
        nullptr,                                                                                     \
        ( unit ),                                                                                    \
        ( ( min ) + CRSF_PARAM_VALUE_OFFSET ),                                                       \
        ( ( max ) + CRSF_PARAM_VALUE_OFFSET ),                                                       \
        ( ( def ) + CRSF_PARAM_VALUE_OFFSET ),                                                       \
        ( ( step ) + CRSF_PARAM_VALUE_OFFSET ),                                                      \
        ( decimalPoint ),                                                                            \
        ( getter ),                                                                                  \
        ( setter ),                                                                                  \
        nullptr                                                                                      \
    }

/** TEXT_SELECTION parameter (options "Opt1;Opt2;Opt3", minimum 0 and maximum are derived from options) */
#define CRSF_PARAM_TEXT_SELECTION_ITEM( parent, name, options, getter, setter, def, unit )           \
    {                                                                                                \
        ( parent ),                                                                                  \
        CRSF_PARAM_TEXT_SELECTION,                                                                   \
        ( name ),                                                                                    \
        ( options ),                                                                                 \
        ( unit ),                                                                                    \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        ( ( def ) + CRSF_PARAM_VALUE_OFFSET ),                                                       \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        0u,                                                                                          \
        ( getter ),                                                                                  \
        ( setter ),                                                                                  \
        nullptr                                                                                      \
    }

/** STRING parameter */
#define CRSF_PARAM_STRING_ITEM( parent, name, getter, setter, maxLength )                            \
    {                                                                                                \
        ( parent ),                                                                                  \
        CRSF_PARAM_STRING,                                                                           \
        ( name ),                                                                                    \
        nullptr,                                                                                     \
        nullptr,                                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        ( ( maxLength ) + CRSF_PARAM_VALUE_OFFSET ),                                                 \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        0u,                                                                                          \
        ( getter ),                                                                                  \
        ( setter ),                                                                                  \
        nullptr                                                                                      \
    }

/** FOLDER parameter (children are all parameters with this folder as parent) */
#define CRSF_PARAM_FOLDER_ITEM( parent, name )                                                       \
    {                                                                                                \
        ( parent ),                                                                                  \
        CRSF_PARAM_FOLDER,                                                                           \
        ( name ),                                                                                    \
        nullptr,                                                                                     \
        nullptr,                                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        0u,                                                                                          \
        nullptr,                                                                                     \
        nullptr,                                                                                     \
        nullptr                                                                                      \
    }

/** INFO parameter (read only text) */
#define CRSF_PARAM_INFO_ITEM( parent, name, getter )                                                 \
    {                                                                                                \
        ( parent ),                                                                                  \
        CRSF_PARAM_INFO,                                                                             \
        ( name ),                                                                                    \
        nullptr,                                                                                     \
        nullptr,                                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        0u,                                                                                          \
        ( getter ),                                                                                  \
        nullptr,                                                                                     \
        nullptr                                                                                      \
    }

/** COMMAND parameter (timeout in 100 ms) */
#define CRSF_PARAM_COMMAND_ITEM( parent, name, getter, setter, timeout )                             \
    {                                                                                                \
        ( parent ),                                                                                  \
        CRSF_PARAM_COMMAND,                                                                          \
        ( name ),                                                                                    \
        nullptr,                                                                                     \
        nullptr,                                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        ( ( timeout ) + CRSF_PARAM_VALUE_OFFSET ),                                                   \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        CRSF_PARAM_VALUE_OFFSET,                                                                     \
        0u,                                                                                          \
        ( getter ),                                                                                  \
        ( setter ),                                                                                  \
        nullptr                                                                                      \
    }

/* ============================== TYPEDEFS ================================== */

/** \brief Parameter number (0 is root folder, configured parameters start with 1) */
typedef uint8_t crsf_ParamNumber_t;


/**
 * \brief Numeric value of parameter (unit defined by the parameter)
 * - Range: 0 - 4 294 967 295
 * - Step size: 1
 * - Offset: 2 147 483 648
 *
 * Macros CRSF_PARAM_xxx_ITEM add the offset to the values passed to them.
 */
typedef uint32_t crsf_ParamNumericValue_t;


/** \brief Count of digits behind decimal point of FLOAT parameter */
typedef uint8_t crsf_DecimalPointCount_t;


/** \brief Serial number of device */
typedef uint32_t crsf_DeviceSerialNumber_t;


/** \brief Hardware ID of device */
typedef uint32_t crsf_DeviceHardwareId_t;


/** \brief Firmware ID of device */
typedef uint32_t crsf_DeviceFirmwareId_t;


/** \brief Version of parameter list (changes when the list changes) */
typedef uint8_t crsf_ParameterVersion_t;


/** \brief Count of options of TEXT_SELECTION parameter */
typedef uint8_t crsf_OptionsCount_t;


/** \brief Index of character in text (options, parameter name) */
typedef uint16_t crsf_CharIndex_t;


/** \brief Index of parameter in configuration array */
typedef uint8_t crsf_ParamIndex_t;


/** \brief Count of parameters in configuration */
typedef uint8_t crsf_ParamCount_t;


/** \brief Length of parameter entry (all chunks) in bytes */
typedef uint8_t crsf_EntryLength_t;


/** \brief Count of chunks of parameter entry */
typedef uint8_t crsf_ChunkCount_t;


/** \brief Number of chunk of parameter entry */
typedef uint8_t crsf_ChunkNumber_t;


/** \brief Offset of chunk in parameter entry buffer [byte] */
typedef uint16_t crsf_ChunkOffset_t;


/** \brief Parameter data type (bits 6 - 0 of data type field) */
typedef enum
{
    CRSF_PARAM_UINT8          = 0u,   /**< Deprecated, not supported (use FLOAT)             */
    CRSF_PARAM_INT8           = 1u,   /**< Deprecated, not supported (use FLOAT)             */
    CRSF_PARAM_UINT16         = 2u,   /**< Deprecated, not supported (use FLOAT)             */
    CRSF_PARAM_INT16          = 3u,   /**< Deprecated, not supported (use FLOAT)             */
    CRSF_PARAM_UINT32         = 4u,   /**< Deprecated, not supported (use FLOAT)             */
    CRSF_PARAM_INT32          = 5u,   /**< Deprecated, not supported (use FLOAT)             */
    CRSF_PARAM_FLOAT          = 8u,   /**< Number with decimal point (INT32 + decimal point) */
    CRSF_PARAM_TEXT_SELECTION = 9u,   /**< Selection of one text option                      */
    CRSF_PARAM_STRING         = 10u,  /**< Editable text                                     */
    CRSF_PARAM_FOLDER         = 11u,  /**< Folder of parameters                              */
    CRSF_PARAM_INFO           = 12u,  /**< Read only text                                    */
    CRSF_PARAM_COMMAND        = 13u,  /**< Command executed by the device                    */
    CRSF_PARAM_OUT_OF_RANGE   = 127u  /**< Requested parameter does not exist                */
}   crsf_ParamType_t;


/** \brief Status / action of COMMAND parameter */
typedef enum
{
    CRSF_CMD_READY               = 0u, /**< Feedback - command is ready                */
    CRSF_CMD_START               = 1u, /**< Input    - start command                   */
    CRSF_CMD_PROGRESS            = 2u, /**< Feedback - command is in progress          */
    CRSF_CMD_CONFIRMATION_NEEDED = 3u, /**< Feedback - host shall confirm or cancel    */
    CRSF_CMD_CONFIRM             = 4u, /**< Input    - confirmed by user               */
    CRSF_CMD_CANCEL              = 5u, /**< Input    - cancelled by user               */
    CRSF_CMD_POLL                = 6u  /**< Input    - request of actual status        */
}   crsf_CmdStatus_t;


/** \brief Visibility of parameter (hidden bit of data type) */
typedef enum
{
    CRSF_PARAM_VISIBLE = 0u, /**< Parameter is shown by host  */
    CRSF_PARAM_HIDDEN        /**< Parameter is hidden by host */
}   crsf_ParamVisibility_t;


/**
 * \brief Value of parameter exchanged with application
 *
 * | Type           | Number                     | Text                     |
 * |----------------|----------------------------|--------------------------|
 * | FLOAT          | value (with decimal point) | -                        |
 * | TEXT_SELECTION | index of selected option   | -                        |
 * | STRING         | -                          | null-terminated value    |
 * | INFO           | -                          | null-terminated info     |
 * | COMMAND        | status / action            | info (getter only)       |
 */
typedef struct
{
    crsf_ParamNumericValue_t  Number; /**< Numeric value, offset 2 147 483 648                  */
    const crsf_Text_t        *Text;   /**< Text value (getter provides pointer to static string) */
}   crsf_ParamValue_t;


/** \brief Parameter getter. Return \ref CRSF_REQUEST_ERROR if the value is not available. */
typedef crsf_RequestState_t ( crsf_ParamGetter_t ) ( crsf_ParamValue_t *value );


/** \brief Parameter setter. Return \ref CRSF_REQUEST_ERROR if the value is not accepted. */
typedef crsf_RequestState_t ( crsf_ParamSetter_t ) ( crsf_ParamValue_t * const value );


/** \brief Returns actual visibility of parameter (parameters can be shown / hidden dynamically) */
typedef crsf_ParamVisibility_t ( crsf_ParamVisibilityGetter_t ) ( void );


/**
 * \brief Configuration of one parameter
 *
 * Configuration array is indexed by parameter number - 1 (array item 0 is
 * parameter 1). Parameter 0 is root folder created by the module. Use
 * CRSF_PARAM_xxx macros for configuration of items.
 *
 * | Field        | FLOAT       | TEXT_SELECTION   | STRING     | FOLDER | INFO   | COMMAND           |
 * |--------------|-------------|------------------|------------|--------|--------|-------------------|
 * | Options      | -           | "Opt1;Opt2;Opt3" | -          | -      | -      | -                 |
 * | Unit         | unit        | unit             | -          | -      | -      | -                 |
 * | Min          | minimum     | -                | -          | -      | -      | -                 |
 * | Max          | maximum     | -                | max length | -      | -      | timeout [100 ms]  |
 * | Default      | default     | default index    | -          | -      | -      | -                 |
 * | Step         | step        | -                | -          | -      | -      | -                 |
 * | DecimalPoint | digits      | -                | -          | -      | -      | -                 |
 * | Getter       | required    | required         | required   | -      | required | required        |
 * | Setter       | optional    | optional         | optional   | -      | -      | required          |
 *
 * Parameter without setter is read only (write request is answered by
 * actual value).
 */
typedef struct
{
    crsf_ParamNumber_t            ParentFolder;     /**< Parameter number of parent folder, 0 = root  */
    crsf_ParamType_t              Type;             /**< Parameter data type                          */
    const crsf_Text_t            *Name;             /**< Null-terminated parameter name               */
    const crsf_Text_t            *Options;          /**< Text selection options (semicolon delimited) */
    const crsf_Text_t            *Unit;             /**< Null-terminated unit                         */
    crsf_ParamNumericValue_t      Min;              /**< Minimal value, offset 2 147 483 648          */
    crsf_ParamNumericValue_t      Max;              /**< Maximal value / length / timeout, offset     */
    crsf_ParamNumericValue_t      Default;          /**< Default value, offset 2 147 483 648          */
    crsf_ParamNumericValue_t      Step;             /**< Recommended step, offset 2 147 483 648       */
    crsf_DecimalPointCount_t      DecimalPoint;     /**< Count of digits behind decimal point         */
    crsf_ParamGetter_t           *Getter;           /**< Value getter                                 */
    crsf_ParamSetter_t           *Setter;           /**< Value setter (null = read only)              */
    crsf_ParamVisibilityGetter_t *VisibilityGetter; /**< Visibility getter (null = always visible)    */
}   crsf_ParamConfig_t;


/** \brief Device information (0x29 Parameter device information) */
typedef struct
{
    const crsf_Text_t         *Name;             /**< Null-terminated device name (also name of root folder) */
    crsf_DeviceSerialNumber_t  SerialNumber;     /**< Serial number                                          */
    crsf_DeviceHardwareId_t    HardwareId;       /**< Hardware ID                                            */
    crsf_DeviceFirmwareId_t    FirmwareId;       /**< Firmware ID                                            */
    crsf_ParameterVersion_t    ParameterVersion; /**< Parameter version number (change when list changes)    */
}   crsf_DeviceInfo_t;

/* ========================== EXPORTED VARIABLES ============================ */

/* ========================= EXPORTED FUNCTIONS ============================= */


#endif /* APPLAYER_CRSF_APP_PARAMS_TYPES_H */
