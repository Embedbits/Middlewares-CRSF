################################################################################
# Author: Mr.Nobody
# file:  CMakeLists.txt
# brief: Hal of the CRSF handler module CRSF - STM32F7 template over the
#        Usart module of Mcal (library CRSF_Hal_Lib).
#
# Copied into Bsp/Hal/CRSF_Hal the first time the project is configured (never
# overwritten afterwards) and added to the build by the CRSF component unless
# Bsp/Hal of the project adds it. The handler CRSF core module links this
# library; CRSF_Hal_Port.h is its public header. The Hal must not link the
# handler module (wrong order of the libraries on the link line otherwise).
################################################################################

#======================== Library configuration ===============================#
# Publicly included directories to provide headers include
set( CRSF_Hal_PublicIncludeDirs

)


# Privately included directories to provide headers include
set( CRSF_Hal_PrivateIncludeDirs
    ${CMAKE_CURRENT_SOURCE_DIR}
)


# Source files list for current library generation
set( CRSF_Hal_SourceFiles
    CRSF_Hal.c
)


# List of public header files provided by the current library
set( CRSF_Hal_PublicHeaders
    CRSF_Hal_Port.h
    CRSF_Hal_Types.h
)


# List of dependent libraries that are publicly used by the current library
set( CRSF_Hal_PublicDependentLibs
    CrsfCore_Lib        # CRSF types of the interface
)


# List of dependent libraries that are privately used by the current library
set( CRSF_Hal_PrivateDependentLibs
    Usart_Lib           # USART with DMA
    Gpio_Lib            # pull-up of the RX pin
)


#========================== Library generation ================================#
# Create library
add_library( CRSF_Hal_Lib STATIC ${CRSF_Hal_SourceFiles} )


# Include necessary libraries to the target
target_link_libraries( CRSF_Hal_Lib
    PUBLIC
        ${CRSF_Hal_PublicDependentLibs}
    PRIVATE
        ${CRSF_Hal_PrivateDependentLibs}
)


# Set public headers directory path in build folder
set( PUBLIC_HEADERS_DIR ${CMAKE_CURRENT_BINARY_DIR}/PublicHeaders )

# Generates the public headers directory in build folder
file( MAKE_DIRECTORY ${PUBLIC_HEADERS_DIR} )

# Process all public headers
foreach( PublicHeader IN LISTS CRSF_Hal_PublicHeaders )

    # Copy (or configure) only the public header there
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/${PublicHeader}
        ${PUBLIC_HEADERS_DIR}/${PublicHeader}
        COPYONLY
    )

endforeach()


# Set include directories for the created target
target_include_directories( CRSF_Hal_Lib
    PUBLIC
        $<BUILD_INTERFACE:${PUBLIC_HEADERS_DIR}>
        $<INSTALL_INTERFACE:include>
        ${CRSF_Hal_PublicIncludeDirs}
    PRIVATE
        ${CRSF_Hal_PrivateIncludeDirs}
)


# Print status message
message( STATUS "CRSF_Hal_Lib library created" )

#========================= Documentation configuration ========================#
if( DOXYGEN_AVAILABLE STREQUAL "ON" )
    Doxygen_AddPath( "${CMAKE_CURRENT_SOURCE_DIR}/" )
endif()

#========================= Unit tests configuration ===========================#
if( UNIT_TESTING_AVAILABLE STREQUAL "ON" )
    UnitTesting_AddPath( "${CMAKE_CURRENT_SOURCE_DIR}/Tests/UnitTests" )
endif()

#===================== Integration tests configuration ========================#
if( INTEGRATION_TESTING_AVAILABLE STREQUAL "ON" )
    IntegrationTesting_AddPath( "${CMAKE_CURRENT_SOURCE_DIR}/Tests/IntegrationTests" )
endif()
