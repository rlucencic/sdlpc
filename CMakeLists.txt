# rpi5pc: the IBM PC/XT and PC/AT on the Raspberry Pi 5.
#
#   cmake -S . -B build -G Ninja && cmake --build build
#   build/rpi5pc --help
#
# The PC itself is esp32pc's (../esp32pc/components/ibmpc, platform
# independent, its own BIOS), the runtime rpi5emu's (../rpi5emu), the x86,
# the uPD765 and the OPL (emu8950) esp32emu's (../esp32emu): all four
# cloned side by side.
cmake_minimum_required(VERSION 3.20)
project(rpi5pc C)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

set(ESP32PC_DIR "${CMAKE_CURRENT_LIST_DIR}/../esp32pc" CACHE PATH "esp32pc checkout: the PC")
if(NOT EXISTS "${ESP32PC_DIR}/components/ibmpc/include/pc.h")
    message(FATAL_ERROR "No esp32pc at ${ESP32PC_DIR}: clone github.com/rlucencic/esp32pc beside rpi5pc")
endif()

add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../rpi5emu" rpi5emu)

file(GLOB PC_SOURCES "${ESP32PC_DIR}/components/ibmpc/*.c")
add_executable(rpi5pc
    src/main.c
    src/settings.c
    ${PC_SOURCES})
target_include_directories(rpi5pc PRIVATE
    src
    "${ESP32PC_DIR}/components/ibmpc/include"
    "${ESP32PC_DIR}/components/ibmpc")
rpi5emu_add_cores(rpi5pc x86 upd765 emu8950 diskspace)
# The web page's packer: dropped files and folders onto a FAT image
rpi5emu_embed(rpi5pc "${ESP32PC_DIR}/main/web/pcfiles.js" pcfiles_js)
target_link_libraries(rpi5pc PRIVATE rpi5emu)
target_compile_options(rpi5pc PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-unused-result -Wno-unused-function)

install(TARGETS rpi5pc)
