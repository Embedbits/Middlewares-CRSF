# Template version: 0.0.1
# Sets the version of CMakeLists.txt file.
# Never, under any circumstances, change this line. It is used by
# the module generation script to identify the template version.

#======================== Library configuration ===============================#
# Publicly included directories to provide headers include
set( CRSF_Prj_PublicIncludeDirs
    
)


# Privately included directories to provide headers include
set( CRSF_Prj_PrivateIncludeDirs
    ${CMAKE_CURRENT_SOURCE_DIR}
)


# Source files list for current library generation
set( CRSF_Prj_SourceFiles
    CRSF_Prj.cpp
    CRSF_Prj_PhyUsart.cpp
)


# List of public header files provided by the current library
set( CRSF_Prj_PublicHeaders
    CRSF_Prj_Port.h
    CRSF_Prj_Types.h
)


# List of dependent libraries that are publicly used by the current library
set( CRSF_Prj_PublicDependentLibs
    CrsfCore_Lib
)


# List of dependent libraries that are privately used by the current library
set( CRSF_Prj_PrivateDependentLibs
    $<$<TARGET_EXISTS:CRSF_Hal_Lib>:CRSF_Hal_Lib>
)


#========================== Library generation ================================#
# Create library
add_library(CRSF_Prj_Lib STATIC ${CRSF_Prj_SourceFiles})


# Include necessary libraries to the target
target_link_libraries( CRSF_Prj_Lib
    PUBLIC 
        ${CRSF_Prj_PublicDependentLibs}
    PRIVATE 
        ${CRSF_Prj_PrivateDependentLibs}
)


# Set public headers directory path in build folder
set(PUBLIC_HEADERS_DIR ${CMAKE_CURRENT_BINARY_DIR}/PublicHeaders)

# Generates the public headers directory in build folder
file(MAKE_DIRECTORY ${PUBLIC_HEADERS_DIR})

# Process all public headers
foreach(PublicHeader IN LISTS CRSF_Prj_PublicHeaders)
    
    # Copy (or configure) only the public header there
    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/${PublicHeader} 
        ${PUBLIC_HEADERS_DIR}/${PublicHeader}
        COPYONLY
    )
    
endforeach()


# Set include directories for the created target
target_include_directories( CRSF_Prj_Lib
    PUBLIC
        $<BUILD_INTERFACE:${PUBLIC_HEADERS_DIR}>
        $<INSTALL_INTERFACE:include>
        ${CRSF_Prj_PublicIncludeDirs}
    PRIVATE
        ${CRSF_Prj_PrivateIncludeDirs}
)


# Print status message
message(STATUS "CRSF_Prj_Lib library created")

#========================= Documentation configuration ========================#
if(DOXYGEN_AVAILABLE STREQUAL "ON")
    Doxygen_AddPath("${CMAKE_CURRENT_SOURCE_DIR}/")
endif()
