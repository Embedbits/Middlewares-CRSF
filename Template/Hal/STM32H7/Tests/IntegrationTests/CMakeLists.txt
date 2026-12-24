#===================== Integration tests configuration ========================#
# Integration tests of the Hal of the CRSF handler module (CRSF_Hal,
# STM32H7 template) on target. Registered in the CMakeLists.txt of the Hal by
# IntegrationTesting_AddPath() and created by IntegrationTesting_Generate() in
# "IntegrationTest" build (see EmBi_Platform/CMake/IntegrationTesting/README.md).
#
# Required wiring is described in the header of ItTest_CRSF_Hal.c (fixture
# feature UART_PAIR of the board inventory).
#
# The test set is independent - target interface (entry point, initialization,
# fault handlers, system reset) is implemented by ItTarget_CRSF_Hal.c and
# all libraries of the firmware are listed here. The Hal under test is
# compiled by the test set with the UART of the pair (ItCRSF_Hal_Config.h
# included in front of CRSF_Hal.c), library CRSF_Hal_Lib is not linked.

get_filename_component(CRSF_HAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)

# StartUp calls BspMain() - the entry point of the test firmware is provided by
# the test set (BspMain.h, ItTarget_CRSF_Hal.c)
if(NOT TARGET BspMain_Lib)
    add_library(BspMain_Lib INTERFACE)
    target_include_directories(BspMain_Lib INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
endif()

IntegrationTesting_Add_Test(
    NAME            CRSF_Hal
    TEST_SOURCE     ItTest_CRSF_Hal.c
    SOURCES         ItTarget_CRSF_Hal.c                  # Target interface of the test set
                    ${CRSF_HAL_DIR}/CRSF_Hal.c        # Module under test
    INCLUDE_DIRS    ${CRSF_HAL_DIR}
    LINK_LIBS       StartUp_Lib                             # Startup code (calls BspMain)
                    Nvic_Lib                                # Fault handlers, system reset (ItTarget)
                    Usart_Lib                               # USART of the Hal and of the peer
                    Gpio_Lib                                # Pull-up of the RX pins
                    CrsfCore_Lib                            # CRSF types of the interface
    TIMEOUT         60
)

# Hal under test on bus A of the fixture feature UART_PAIR
set_source_files_properties(${CRSF_HAL_DIR}/CRSF_Hal.c
    PROPERTIES
        COMPILE_OPTIONS "-include;${CMAKE_CURRENT_SOURCE_DIR}/ItCRSF_Hal_Config.h"
)
