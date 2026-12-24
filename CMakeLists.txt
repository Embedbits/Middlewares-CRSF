################################################################################
# Author: Mr.Nobody
# file:  CMakeLists.txt
# brief: CRSF middleware - root of the vendored component
#        (Middlewares/Core/CRSF).
#
# Content of the component:
#   CRSF/       CRSF stack library (CrsfCore_Lib) together with its unit
#               tests (CRSF/Tests)
#   Example/    Template of the project handler module CRSFApp
#
# The component creates and wires its handler module itself - the middleware
# import of EmBi platform does not scaffold a handler module for a component
# with Example/. The first time the project is configured, the example is
# copied into the handler module folder Middlewares/CRSFApp (CRSFApp.cpp,
# CRSFApp_Port.h, CRSFApp_Hal.h, CRSFApp_PhyUsart.*, CMakeLists.txt). The
# handler module belongs to the project and it is never overwritten
# afterwards. It is added to the build here, after the stack library it
# links, unless Middlewares.cmake of the project adds it.
#
# A project imported by an older middleware import contains the unmodified
# scaffold of the handler module (CRSFApp.c with empty CRSFApp_Task) wired by
# Middlewares.cmake - the scaffold is replaced by the example. A project with
# the handler module of an older version of the component (Middlewares/CRSF
# with Crsf_Example.cpp) keeps it - CRSFApp is not created, so the handler
# module is never built twice.
################################################################################

#========================== Handler module seeding ============================#

# Middlewares/Core/CRSF -> Middlewares
get_filename_component(CRSF_CORE_DIR "${CMAKE_CURRENT_LIST_DIR}" DIRECTORY)
get_filename_component(CRSF_CORE_DIR_NAME "${CRSF_CORE_DIR}" NAME)
get_filename_component(CRSF_MIDDLEWARES_DIR "${CRSF_CORE_DIR}" DIRECTORY)

# Name of the project handler module (folder, files, library CRSFApp_Lib)
set(CRSF_HANDLER_NAME "CRSFApp")

set(CRSF_EXAMPLE_DIR  "${CMAKE_CURRENT_LIST_DIR}/Example")
set(CRSF_HANDLER_DIR  "${CRSF_MIDDLEWARES_DIR}/${CRSF_HANDLER_NAME}")

# Handler module of an older version of the component (folder, main source)
set(CRSF_LEGACY_HANDLER_DIR     "${CRSF_MIDDLEWARES_DIR}/CRSF")
set(CRSF_LEGACY_HANDLER_SOURCE  "${CRSF_LEGACY_HANDLER_DIR}/Crsf_Example.cpp")

#------------------------------------------------------------------------------#
# Copies the example into the handler module folder Middlewares/CRSFApp
# (files of the example overwrite files with the same name).
#------------------------------------------------------------------------------#
function(Crsf_CopyExample)

    file(MAKE_DIRECTORY "${CRSF_HANDLER_DIR}")

    file(GLOB EXAMPLE_FILES LIST_DIRECTORIES false "${CRSF_EXAMPLE_DIR}/*")

    foreach(EXAMPLE_FILE IN LISTS EXAMPLE_FILES)
        get_filename_component(EXAMPLE_FILE_NAME "${EXAMPLE_FILE}" NAME)
        file(COPY_FILE "${EXAMPLE_FILE}" "${CRSF_HANDLER_DIR}/${EXAMPLE_FILE_NAME}")
    endforeach()

endfunction()

#------------------------------------------------------------------------------#
# Creates the project handler module Middlewares/CRSFApp from the example if
# the example has not been copied yet (CRSFApp.cpp does not exist).
#
# The folder can contain the empty scaffold of an older middleware import of
# EmBi platform (ModuleInit). The scaffold is replaced by the example only if
# it is still unmodified (scaffold CRSFApp.c with empty CRSFApp_Task) -
# scaffold files not provided by the example (CRSFApp.c, CRSFApp.h,
# CRSFApp_Types.h) are removed. Otherwise the folder is left untouched - it is
# the handler module of the project.
#
# No handler module is created when the component is not located in
# Middlewares/Core, when it is configured by standalone unit testing
# (UNIT_TEST_MODULE_PATH) or when the project keeps the handler module of an
# older version of the component (Middlewares/CRSF).
#
# OUT_HANDLER_USED [out]: TRUE - the handler module folder belongs to this
#                         configuration (to be added to the build when it
#                         contains CMakeLists.txt), FALSE - not used.
#------------------------------------------------------------------------------#
function(Crsf_SeedHandlerModule OUT_HANDLER_USED)

    set(HANDLER_USED TRUE)
    set(SCAFFOLD_SOURCE "${CRSF_HANDLER_DIR}/${CRSF_HANDLER_NAME}.c")

    file(GLOB HANDLER_FILES "${CRSF_HANDLER_DIR}/*")

    if(NOT CRSF_CORE_DIR_NAME STREQUAL "Core")

        message(STATUS "CRSF: not located in Middlewares/Core, handler module is not created.")
        set(HANDLER_USED FALSE)

    elseif(DEFINED UNIT_TEST_MODULE_PATH)

        message(STATUS "CRSF: standalone unit testing, handler module is not created.")
        set(HANDLER_USED FALSE)

    elseif(EXISTS "${CRSF_HANDLER_DIR}/${CRSF_HANDLER_NAME}.cpp")

        message(STATUS "CRSF: handler module ${CRSF_HANDLER_DIR} found.")

    elseif(EXISTS "${CRSF_LEGACY_HANDLER_SOURCE}")

        message(WARNING "CRSF: handler module of an older version found in ${CRSF_LEGACY_HANDLER_DIR} "
                        "(Crsf_Example.cpp, functions CrsfExample_*) - ${CRSF_HANDLER_NAME} is not created. "
                        "Rename it to ${CRSF_HANDLER_NAME} (folder, files, functions ${CRSF_HANDLER_NAME}_*) "
                        "or delete it to get the example.")
        set(HANDLER_USED FALSE)

    elseif(EXISTS "${SCAFFOLD_SOURCE}")

        file(READ "${SCAFFOLD_SOURCE}" SCAFFOLD_CONTENT)

        string(FIND "${SCAFFOLD_CONTENT}" "This function shall be called in the main loop of the application" SCAFFOLD_TEXT_INDEX)

        if(SCAFFOLD_TEXT_INDEX EQUAL -1)

            message(WARNING "CRSF: ${CRSF_HANDLER_DIR} contains handler module of the project (${CRSF_HANDLER_NAME}.c), "
                            "example is not copied. Delete the folder to get the example.")

        elseif(NOT SCAFFOLD_CONTENT MATCHES "void ${CRSF_HANDLER_NAME}_Task\\( void \\)[\r\n]+\\{[ \t\r\n]*\\}")

            message(WARNING "CRSF: ${CRSF_HANDLER_DIR} contains handler module of the project (${CRSF_HANDLER_NAME}.c), "
                            "example is not copied. Delete the folder to get the example.")

        else()

            Crsf_CopyExample()

            # Scaffold files not provided by the example
            file(REMOVE "${SCAFFOLD_SOURCE}"
                        "${CRSF_HANDLER_DIR}/${CRSF_HANDLER_NAME}.h"
                        "${CRSF_HANDLER_DIR}/${CRSF_HANDLER_NAME}_Types.h")

            message(STATUS "CRSF: scaffold ${CRSF_HANDLER_DIR} replaced by example - implement CRSFApp_Hal.h and adapt "
                           "it to the application (tests of the scaffold in Tests/ are no longer built).")

        endif()

    elseif(HANDLER_FILES)

        message(WARNING "CRSF: ${CRSF_HANDLER_DIR} is not empty, example is not copied. "
                        "Delete the folder to get the example.")

    else()

        Crsf_CopyExample()

        message(STATUS "CRSF: handler module created from example in ${CRSF_HANDLER_DIR} - "
                       "implement CRSFApp_Hal.h and adapt it to the application.")

    endif()

    set(${OUT_HANDLER_USED} ${HANDLER_USED} PARENT_SCOPE)

endfunction()

#------------------------------------------------------------------------------#
# Checks whether Middlewares.cmake of the project adds the handler module
# folder (written by an older middleware import of EmBi platform).
#
# OUT_WIRED [out]: TRUE - Middlewares.cmake adds Middlewares/CRSFApp,
#                  FALSE - it does not.
#------------------------------------------------------------------------------#
function(Crsf_IsHandlerWiredByProject OUT_WIRED)

    set(WIRED FALSE)
    set(MIDDLEWARES_CMAKE "${CRSF_MIDDLEWARES_DIR}/Middlewares.cmake")
    set(HANDLER_LINE "add_subdirectory(\${CMAKE_CURRENT_LIST_DIR}/${CRSF_HANDLER_NAME})")

    if(EXISTS "${MIDDLEWARES_CMAKE}")

        file(READ "${MIDDLEWARES_CMAKE}" MIDDLEWARES_CONTENT)

        string(FIND "${MIDDLEWARES_CONTENT}" "${HANDLER_LINE}" HANDLER_LINE_INDEX)

        if(HANDLER_LINE_INDEX EQUAL -1)
            set(WIRED FALSE)
        else()
            set(WIRED TRUE)
        endif()

    else()

        set(WIRED FALSE)

    endif()

    set(${OUT_WIRED} ${WIRED} PARENT_SCOPE)

endfunction()


Crsf_SeedHandlerModule(CRSF_HANDLER_USED)

#============================ Stack library ===================================#

add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/CRSF)

#========================= Project handler module =============================#
# Added here, after the stack library it links - unless Middlewares.cmake of
# the project adds it (older middleware import) or it is already added.

Crsf_IsHandlerWiredByProject(CRSF_HANDLER_WIRED)

if(NOT CRSF_HANDLER_USED)

    message(STATUS "CRSF: handler module ${CRSF_HANDLER_NAME} is not added to the build.")

elseif(NOT EXISTS "${CRSF_HANDLER_DIR}/CMakeLists.txt")

    message(WARNING "CRSF: ${CRSF_HANDLER_DIR} contains no CMakeLists.txt, handler module is not added to the build.")

elseif(CRSF_HANDLER_WIRED)

    message(STATUS "CRSF: handler module ${CRSF_HANDLER_NAME} is added to the build by Middlewares.cmake.")

elseif(TARGET ${CRSF_HANDLER_NAME}_Lib)

    message(STATUS "CRSF: handler module ${CRSF_HANDLER_NAME} is already added to the build.")

else()

    add_subdirectory("${CRSF_HANDLER_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/${CRSF_HANDLER_NAME}")

endif()
