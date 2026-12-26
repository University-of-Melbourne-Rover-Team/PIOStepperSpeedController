if(NOT DEFINED PICO_SDK_PATH)
    message(FATAL_ERROR "PICO_SDK_PATH must be defined before including this library")
endif()

# Create library target
add_library(PIOStepperSpeedController
    ${CMAKE_CURRENT_SOURCE_DIR}/PIOStepper.cxx
    ${CMAKE_CURRENT_SOURCE_DIR}/Converter.cxx
)

# public headers use concepts, so anything that includes them needs C++20
target_compile_features(PIOStepperSpeedController PUBLIC cxx_std_20)

# Generate the PIO header into the build tree
set(PIO_STEPPER_GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
pico_generate_pio_header(PIOStepperSpeedController
    ${CMAKE_CURRENT_SOURCE_DIR}/PIOStepperSpeedController.pio
    OUTPUT_DIR ${PIO_STEPPER_GENERATED_DIR}/PIOStepperSpeedController
)

# Set include directories
target_include_directories(PIOStepperSpeedController
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${PIO_STEPPER_GENERATED_DIR}
)

# Link against pico dependencies
target_link_libraries(PIOStepperSpeedController PUBLIC
    hardware_pio
)

target_compile_options(PIOStepperSpeedController PRIVATE
    $<TARGET_PROPERTY:pico_cxx_options,INTERFACE_COMPILE_OPTIONS>
)
target_compile_definitions(PIOStepperSpeedController PRIVATE
    $<TARGET_PROPERTY:pico_cxx_options,INTERFACE_COMPILE_DEFINITIONS>
)

