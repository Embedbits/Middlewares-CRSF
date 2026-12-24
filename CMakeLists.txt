################################################################################
# Author: Mr.Nobody
# file:  CMakeLists.txt
# brief: CRSF middleware - root of the vendored component
#        (Middlewares/Core/CRSF).
#
# Content of the component:
#   CRSF/       CRSF stack library (CrsfCore_Lib) together with its unit
#               tests (CRSF/Tests)
#   Template/App/
#               Template of the project handler module CRSF_Prj
#   Template/Hal/<family>/
#               Templates of the Hal of the handler module (module
#               CRSF_Hal over the Usart module of Mcal, library CRSF_Hal_Lib)
#
# The component creates and wires its handler module and its Hal itself. The
# first time the project is configured, the template is copied into the
# handler module folder Middlewares/CRSF_Prj (CRSF_Prj.cpp, CRSF_Prj.h,
# CRSF_Prj_Port.h, CRSF_Prj_Types.h, CRSF_Prj_PhyUsart.*, CMakeLists.txt) and
# the Hal template of the MCU family into Bsp/Hal/CRSF_Hal. Both belong to the
# project and they are never overwritten afterwards. The installation adds
# the folders to Middlewares.cmake and Bsp/Hal/CMakeLists.txt of the project if
# they do not add them yet (used from the next configuration); until then the
# handler module and the Hal are added to the build here.
#
# A project imported by an older middleware import contains the unmodified
# scaffold of the handler module (CRSF_Prj.c with empty CRSF_Prj_Task) wired by
# Middlewares.cmake - the configuration asks to delete the folder, the next
# configuration copies the template into it. A project with
# the handler module of an older version of the component (Middlewares/CRSF
# with Crsf_Example.cpp) keeps it - CRSF_Prj is not created, so the handler
# module is never built twice.
################################################################################

#========================== Handler module seeding ============================#

# Middlewares/Core/CRSF -> Middlewares
get_filename_component(CRSF_CORE_PATH        "${CMAKE_CURRENT_LIST_DIR}" DIRECTORY)
get_filename_component(CRSF_CORE_DIR_NAME    "${CRSF_CORE_PATH}" NAME)
get_filename_component(CRSF_MIDDLEWARES_PATH "${CRSF_CORE_PATH}" DIRECTORY)
get_filename_component(CRSF_NAME             "${CMAKE_CURRENT_SOURCE_DIR}" NAME)

# Name of the project handler module (folder, files, library CRSF_Prj_Lib)
set(CRSF_PRJ_HANDLER_NAME        "${CRSF_NAME}_Prj")
set(CRSF_TEMPLATE_DIR_PATH       "${CMAKE_CURRENT_LIST_DIR}/Template")
set(CRSF_PRJ_HANDLER_TARGET_PATH "${CRSF_MIDDLEWARES_PATH}/${CRSF_PRJ_HANDLER_NAME}")

# Hal templates of the MCU families and Hal of the project (library CRSF_Hal_Lib)
set(CRSF_HAL_TARGET_FOLDER_NAME "${CRSF_NAME}_Hal")
set(CRSF_HAL_TEMPLATE_PATH      "${CRSF_TEMPLATE_DIR_PATH}/Hal")
set(CRSF_HAL_TARGET_PATH        "${PLATFORM_ROOT_PATH}/Bsp/Hal/${CRSF_HAL_TARGET_FOLDER_NAME}")

# Module of the Hal (files CRSF_Hal*, library CRSF_Hal_Lib)
set(CRSF_HAL_NAME               "${CRSF_NAME}_Hal")

# Handler module of an older version of the component (folder, main source)
set(CRSF_LEGACY_HANDLER_DIR    "${CRSF_MIDDLEWARES_PATH}/CRSF")
set(CRSF_LEGACY_HANDLER_SOURCE "${CRSF_LEGACY_HANDLER_DIR}/Crsf_Example.cpp")


# CMake files of the project which add the handler module and the Hal folders
set(CRSF_MIDDLEWARES_CMAKE "${CRSF_MIDDLEWARES_PATH}/Middlewares.cmake")
set(CRSF_BSP_HAL_CMAKE     "${PLATFORM_ROOT_PATH}/Bsp/Hal/CMakeLists.txt")


#------------------------------------------------------------------------------#
# Checks whether a CMake file of the project adds a folder next to it
# (add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/<folder>)).
#
# CMAKE_FILE        [in]:  Middlewares.cmake or Bsp/Hal/CMakeLists.txt
# FOLDER_NAME       [in]:  Name of the added folder
# INCLUDE_STATE_OUT [out]: TRUE - the file adds the folder, FALSE - it does not
#------------------------------------------------------------------------------#
function(Crsf_Get_IncludeState CMAKE_FILE FOLDER_NAME INCLUDE_STATE_OUT)

    set(WIRED FALSE)
    set(INCLUDE_LINE "add_subdirectory(\${CMAKE_CURRENT_LIST_DIR}/${FOLDER_NAME})")

    if(EXISTS "${CMAKE_FILE}")

        file(READ "${CMAKE_FILE}" CMAKE_FILE_CONTENT)

        string(FIND "${CMAKE_FILE_CONTENT}" "${INCLUDE_LINE}" INCLUDE_LINE_INDEX)

        if(INCLUDE_LINE_INDEX EQUAL -1)
            set(WIRED FALSE)
        else()
            set(WIRED TRUE)
        endif()

    else()

        set(WIRED FALSE)

    endif()

    set(${INCLUDE_STATE_OUT} ${WIRED} PARENT_SCOPE)

endfunction()


#------------------------------------------------------------------------------#
# Adds a folder to a CMake file of the project if the file does not add it yet.
# The folder is added only while it exists (a deleted folder is created again
# by the next configuration). The file reads the new lines in the next
# configuration - the current one adds the folder from this CMakeLists.txt.
#
# CMAKE_FILE  [in]: Middlewares.cmake or Bsp/Hal/CMakeLists.txt
# FOLDER_NAME [in]: Name of the added folder
#------------------------------------------------------------------------------#
function(Crsf_AddInclude CMAKE_FILE FOLDER_NAME)

    Crsf_Get_IncludeState("${CMAKE_FILE}" "${FOLDER_NAME}" INCLUDED)

    if(INCLUDED)

        message(STATUS "CRSF: ${CMAKE_FILE} adds ${FOLDER_NAME}.")

    elseif(NOT EXISTS "${CMAKE_FILE}")

        message(WARNING "CRSF: ${CMAKE_FILE} not found - ${FOLDER_NAME} is not added to it.")

    else()

        file(APPEND "${CMAKE_FILE}"
            "\nif(EXISTS \"\${CMAKE_CURRENT_LIST_DIR}/${FOLDER_NAME}\")\n"
            "    add_subdirectory(\${CMAKE_CURRENT_LIST_DIR}/${FOLDER_NAME})\n"
            "endif()\n"
        )

        message(STATUS "CRSF: ${FOLDER_NAME} added to ${CMAKE_FILE}.")

    endif()

endfunction()


#------------------------------------------------------------------------------#
# Copies the template of the handler module (Template/App) into the handler
# module folder Middlewares/CRSF_Prj (files of the template overwrite files
# with the same name).
#------------------------------------------------------------------------------#
function(Crsf_CopyPrjTemplate)

    file(MAKE_DIRECTORY "${CRSF_PRJ_HANDLER_TARGET_PATH}")

    file(GLOB TEMPLATE_FILES LIST_DIRECTORIES false "${CRSF_TEMPLATE_DIR_PATH}/Prj/*")

    foreach(TEMPLATE_FILE IN LISTS TEMPLATE_FILES)
        get_filename_component(TEMPLATE_FILE_NAME "${TEMPLATE_FILE}" NAME)
        file(COPY_FILE "${TEMPLATE_FILE}" "${CRSF_PRJ_HANDLER_TARGET_PATH}/${TEMPLATE_FILE_NAME}")
    endforeach()

endfunction()


#------------------------------------------------------------------------------#
# Creates the Hal of the project Bsp/Hal/${CRSF_HAL_TARGET_FOLDER_NAME} from the
# Hal template of the MCU family (Template/Hal/<family> with its tests, STM32H5
# for MCU_FAMILY_ID STM32H5xx, STM32H7 also for STM32H7RSxx - same Usart module
# of Mcal) if the folder does not exist. An existing folder is the Hal of the
# project - it is never overwritten.
#
# OUT_HAL_USED [out]: TRUE  - Bsp/Hal/${CRSF_HAL_TARGET_FOLDER_NAME} belongs to
#                             this configuration (added to the build here when
#                             it contains CMakeLists.txt, unless
#                             Bsp/Hal/CMakeLists.txt adds it),
#                     FALSE - no Hal (family not defined or no template)
#------------------------------------------------------------------------------#
function(Crsf_InstallHal OUT_HAL_USED)

    set(HAL_USED TRUE)

    string(REGEX REPLACE "(RS)?xx$" "" HAL_FAMILY "${MCU_FAMILY_ID}")

    set(HAL_FAMILY_SOURCE_DIR "${CRSF_HAL_TEMPLATE_PATH}/${HAL_FAMILY}")

    if(NOT DEFINED MCU_FAMILY_ID)

        message(STATUS "CRSF: MCU family not defined, Hal is not created.")
        set(HAL_USED FALSE)

    elseif(EXISTS "${CRSF_HAL_TARGET_PATH}")

        message(STATUS "CRSF: Hal ${CRSF_HAL_TARGET_PATH} already exists.")

    elseif(NOT EXISTS "${HAL_FAMILY_SOURCE_DIR}")

        message(WARNING "CRSF: no Hal template for ${HAL_FAMILY} - implement ${CRSF_HAL_NAME}_Port.h of the handler "
                        "module in ${CRSF_HAL_TARGET_PATH} (CMakeLists.txt creating library ${CRSF_HAL_NAME}_Lib).")
        set(HAL_USED FALSE)

    else()

        file(MAKE_DIRECTORY "${CRSF_HAL_TARGET_PATH}")
        file(COPY "${HAL_FAMILY_SOURCE_DIR}/." DESTINATION "${CRSF_HAL_TARGET_PATH}")

        message(STATUS "CRSF: Hal created from template ${HAL_FAMILY} in ${CRSF_HAL_TARGET_PATH} - "
                       "adapt the USART, the pins and the DMA in ${CRSF_HAL_NAME}.h to the board.")

    endif()

    if(HAL_USED)
        Crsf_AddInclude("${CRSF_BSP_HAL_CMAKE}" "${CRSF_HAL_TARGET_FOLDER_NAME}")
    else()
        # No Hal - Bsp/Hal/CMakeLists.txt is not changed
    endif()

    set(${OUT_HAL_USED} ${HAL_USED} PARENT_SCOPE)

endfunction()


#------------------------------------------------------------------------------#
# Creates the project handler module Middlewares/CRSF_Prj from the template if
# the folder does not exist or is empty. An existing folder is never changed:
# - CRSF_Prj.cpp exists - handler module of the project (from the template).
# - unmodified scaffold of an older middleware import of EmBi platform
#   (ModuleInit, CRSF_Prj.c with empty CRSF_Prj_Task) - the configuration asks
#   to delete the folder, the next configuration copies the template.
# - any other content - handler module of the project.
#
# No handler module is created when the component is not located in
# Middlewares/Core, when it is configured by standalone unit testing
# (UNIT_TEST_MODULE_PATH) or when the project keeps the handler module of an
# older version of the component (Middlewares/CRSF).
#
# OUT_HANDLER_USED [out]: TRUE  - the application handler module folder belongs
#                                 to this configuration (added to the build
#                                 here, unless Middlewares.cmake adds it),
#                         FALSE - no application handler module (not located
#                                 in Middlewares/Core, standalone unit testing,
#                                 handler of an older version)
#------------------------------------------------------------------------------#
function(Crsf_InstallAppHandler OUT_HANDLER_USED)

    set(HANDLER_USED TRUE)
    set(CRSF_PRJ_HANDLER_PATH "${CRSF_PRJ_HANDLER_TARGET_PATH}/${CRSF_PRJ_HANDLER_NAME}.c")

    file(GLOB CRSF_PRJ_HANDLER_TARGET_FILES "${CRSF_PRJ_HANDLER_TARGET_PATH}/*")

    if(NOT CRSF_CORE_DIR_NAME STREQUAL "Core")

        message(STATUS "CRSF: not located in Middlewares/Core, handler module is not created.")
        set(HANDLER_USED FALSE)

    elseif(DEFINED UNIT_TEST_MODULE_PATH)

        message(STATUS "CRSF: standalone unit testing, handler module is not created.")
        set(HANDLER_USED FALSE)

    elseif(EXISTS "${CRSF_PRJ_HANDLER_TARGET_PATH}/${CRSF_PRJ_HANDLER_NAME}.cpp")

        message(STATUS "CRSF: Project handler module ${CRSF_PRJ_HANDLER_NAME} found.")

    elseif(EXISTS "${CRSF_LEGACY_HANDLER_SOURCE}")

        message(WARNING "CRSF: Project handler module of an older version found in ${CRSF_LEGACY_HANDLER_DIR} "
                        "(Crsf_Example.cpp, functions CrsfExample_*) - ${CRSF_PRJ_HANDLER_NAME} is not created. "
                        "Rename it to ${CRSF_PRJ_HANDLER_NAME} (folder, files, functions ${CRSF_PRJ_HANDLER_NAME}_*) "
                        "or delete it to get the newest template.")
        set(HANDLER_USED FALSE)

    elseif(EXISTS "${CRSF_PRJ_HANDLER_PATH}")

        file(READ "${CRSF_PRJ_HANDLER_PATH}" CRSF_PRJ_HANDLER_CONTENT)

        set(SCAFFOLD_TEXT "This function shall be called in the main loop of the application")
        set(SCAFFOLD_TASK "void ${CRSF_PRJ_HANDLER_NAME}_Task\\( void \\)[\r\n]+\\{[ \t\r\n]*\\}")

        string(FIND "${CRSF_PRJ_HANDLER_CONTENT}" "${SCAFFOLD_TEXT}" APP_HANDLER_TEXT_INDEX)

        if(APP_HANDLER_TEXT_INDEX EQUAL -1)

            message(WARNING "CRSF: ${CRSF_PRJ_HANDLER_TARGET_PATH} contains handler module of the project "
                            "(${CRSF_PRJ_HANDLER_NAME}.c), template is not copied. "
                            "Delete the folder to get the template.")

        elseif(NOT CRSF_PRJ_HANDLER_CONTENT MATCHES "${SCAFFOLD_TASK}")

            message(WARNING "CRSF: ${CRSF_PRJ_HANDLER_TARGET_PATH} contains handler module of the project "
                            "(${CRSF_PRJ_HANDLER_NAME}.c), template is not copied. "
                            "Delete the folder to get the template.")

        else()

            message(STATUS "CRSF: Project handler is not correct. Please remove it. "
                           "Next build will generate application template handler.")

        endif()

    elseif(CRSF_PRJ_HANDLER_TARGET_FILES)

        message(STATUS "CRSF: Project handler in ${CRSF_PRJ_HANDLER_TARGET_PATH} already exists. "
                       "You can delete the folder to get the application template handler.")

    else()

        Crsf_CopyPrjTemplate()

        message(STATUS "CRSF: handler module created from template in ${CRSF_PRJ_HANDLER_TARGET_PATH} - "
                       "adapt it to the application.")

    endif()

    if(HANDLER_USED)
        Crsf_AddInclude("${CRSF_MIDDLEWARES_CMAKE}" "${CRSF_PRJ_HANDLER_NAME}")
    else()
        # No handler module - Middlewares.cmake is not changed
    endif()

    set(${OUT_HANDLER_USED} ${HANDLER_USED} PARENT_SCOPE)

endfunction()


#========================== Main functionality ================================#

# Middlewares.cmake is processed after Middlewares/Core: when it contains the
# line of the handler module at the start of this configuration, it adds the
# folder later in this configuration (also a folder created just now). The
# state is read before the installation adds the line (the file is already
# read, the added line is used from the next configuration).
# Bsp/Hal/CMakeLists.txt is processed before Middlewares: the Hal it added
# exists as target, otherwise the Hal is added here.
Crsf_Get_IncludeState("${CRSF_MIDDLEWARES_CMAKE}" "${CRSF_PRJ_HANDLER_NAME}" CRSF_PRJ_HANDLER_INCLUDE_STATE)

Crsf_InstallAppHandler(CRSF_HANDLER_USED)

if(CRSF_HANDLER_USED)
    Crsf_InstallHal(CRSF_HAL_USED)
else()
    set(CRSF_HAL_USED FALSE)
endif()

#---------------------------- Stack library -----------------------------------#

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/CRSF)

#------------------------- Project handler module -----------------------------#
# Added here, after the stack library it links - unless Middlewares.cmake of
# the project adds it (older middleware import) or it is already added.

if(NOT CRSF_HANDLER_USED)

    message(STATUS "CRSF: Project handler module ${CRSF_PRJ_HANDLER_NAME} is not added to the build.")

elseif(NOT EXISTS "${CRSF_PRJ_HANDLER_TARGET_PATH}/CMakeLists.txt")

    message(WARNING "CRSF: ${CRSF_PRJ_HANDLER_TARGET_PATH} contains no CMakeLists.txt, "
                    "handler module is not added to the build.")

elseif(CRSF_PRJ_HANDLER_INCLUDE_STATE)

    message(STATUS "CRSF: Project handler module ${CRSF_PRJ_HANDLER_NAME} is added to the build by Middlewares.cmake.")

elseif(TARGET ${CRSF_PRJ_HANDLER_NAME}_Lib)

    message(STATUS "CRSF: Project handler module ${CRSF_PRJ_HANDLER_NAME} is already added to the build.")

else()

    add_subdirectory("${CRSF_PRJ_HANDLER_TARGET_PATH}" "${CMAKE_CURRENT_BINARY_DIR}/${CRSF_PRJ_HANDLER_NAME}")

endif()

#----------------------------- Hal of the project -----------------------------#
# Added here together with the handler module that links it - unless
# Bsp/Hal/CMakeLists.txt (processed before) has already added it.

if(NOT CRSF_HAL_USED)

    message(STATUS "CRSF: Hal ${CRSF_HAL_NAME} is not added to the build.")

elseif(TARGET ${CRSF_HAL_NAME}_Lib)

    message(STATUS "CRSF: Hal ${CRSF_HAL_NAME} is added to the build by Bsp/Hal/CMakeLists.txt.")

elseif(NOT EXISTS "${CRSF_HAL_TARGET_PATH}/CMakeLists.txt")

    message(WARNING "CRSF: ${CRSF_HAL_TARGET_PATH} contains no CMakeLists.txt, Hal is not added to the build.")

else()

    add_subdirectory("${CRSF_HAL_TARGET_PATH}" "${CMAKE_CURRENT_BINARY_DIR}/${CRSF_HAL_NAME}")

endif()
