cmake_minimum_required(VERSION 3.13)
enable_language(ASM)

project( codal-rp2040 )

include("${CODAL_UTILS_LOCATION}")

RECURSIVE_FIND_DIR(TOP_LEVEL_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/inc" "*.h")
RECURSIVE_FIND_FILE(TOP_LEVEL_SOURCE0 "${CMAKE_CURRENT_SOURCE_DIR}/source" "*.cpp")
RECURSIVE_FIND_FILE(TOP_LEVEL_SOURCE1 "${CMAKE_CURRENT_SOURCE_DIR}/source" "*.c")

list(APPEND TOP_LEVEL_SOURCE0 "asm/CortexContextSwitch.S")

# The pico-sdk (2.x) to use: an explicit PICO_SDK_PATH (cmake variable, or environment variable as is customary
# for pico-sdk projects) takes precedence over the bundled submodule.
if (NOT PICO_SDK_PATH)
    if (DEFINED ENV{PICO_SDK_PATH})
        set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}")
    else()
        set(PICO_SDK_PATH "${CMAKE_CURRENT_SOURCE_DIR}/pico-sdk")
    endif()
endif()

# The chip and board can be selected by the codal target via "cmake_definitions" in its target.json, i.e. PICO_PLATFORM
# rp2040 or rp2350-arm-s and PICO_BOARD (pico, pico2, none, ...). Defaults are kept compatible with codal-pi-pico.
if (NOT PICO_PLATFORM)
    set(PICO_PLATFORM "rp2040")
endif()
if (NOT PICO_BOARD)
    set(PICO_BOARD "pico")
endif()
set(PICO_CONFIG_HEADER_FILES "${CMAKE_CURRENT_SOURCE_DIR}/inc/sdk_config.h")
# codal-core provides malloc & friends, do not let pico-sdk wrap them
set(SKIP_PICO_MALLOC 1)

include(${PICO_SDK_PATH}/pico_sdk_init.cmake)
pico_sdk_init()

set(TARGET_DEPS
    cmsis_core
    hardware_sync
    hardware_irq
    hardware_gpio
    hardware_spi
    hardware_i2c
    hardware_uart
    hardware_pwm
    hardware_flash
    hardware_pio
    hardware_dma
    hardware_regs
    hardware_structs
    hardware_exception
    hardware_timer
    pico_platform
    pico_runtime
    pico_float
    pico_double)

if (PICO_RP2040)
    list(APPEND TARGET_DEPS hardware_divider)
endif()

# create our target
add_library(codal-rp2040 ${TOP_LEVEL_SOURCE} ${TOP_LEVEL_SOURCE0} ${TOP_LEVEL_SOURCE1})

target_link_libraries(codal-rp2040 codal-core ${TARGET_DEPS})

# expose it to parent cmake.
target_include_directories(codal-rp2040 PUBLIC ${TOP_LEVEL_INCLUDE_DIRS})
