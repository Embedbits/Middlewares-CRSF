#======================== Unit tests configuration ============================#
# Unit tests of the Hal of the CRSF handler module (CRSF_Hal, STM32H7
# template). Registered in the CMakeLists.txt of the Hal by
# UnitTesting_AddPath() and created by UnitTesting_Generate() in "UnitTest"
# build (see EmBi_Platform/CMake/UnitTesting/README.md).
#
# The test set is independent - it lists everything it needs: code under test,
# mocked headers of the Usart and Gpio modules of Mcal and the include
# directories of the CRSF types (stack library CrsfCore_Lib).

get_filename_component(CRSF_HAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
get_filename_component(CRSF_HAL_MCAL_DIR "${CRSF_HAL_DIR}/../../Mcal" ABSOLUTE)

UnitTesting_Add_Test(
    NAME            CRSF_Hal
    TEST_SOURCE     Test_CRSF_Hal.c
    UUT_SOURCES     ${CRSF_HAL_DIR}/CRSF_Hal.c
    MOCK_HEADERS    ${CRSF_HAL_MCAL_DIR}/Usart/Usart_Port.h
                    ${CRSF_HAL_MCAL_DIR}/Gpio/Gpio_Port.h
    INCLUDE_DIRS    ${CRSF_HAL_DIR}
                    ${CRSF_HAL_MCAL_DIR}/Usart
                    ${CRSF_HAL_MCAL_DIR}/Gpio
                    ${CRSF_HAL_MCAL_DIR}/Dma                 # DMA types of the Usart module
                    ${CRSF_HAL_MCAL_DIR}/Gpdma               # (Gpdma on STM32H7R/S)
                    $<TARGET_PROPERTY:CrsfCore_Lib,INTERFACE_INCLUDE_DIRECTORIES>
    FORCE_INCLUDES  ${UNIT_TESTING_CMSIS_HOST_HEADER}   # Replaces cmsis_gcc.h (ARM assembler)
    HOST_LIBS       Ral_Lib                             # Device headers of the MCU for host
    COVERAGE_EXCLUDE ".*/Ral/.*"
)
