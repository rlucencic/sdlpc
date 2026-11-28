# sdlpc: the IBM PC/XT and PC/AT with SDL 3.
#
#   cmake -S . -B build -G Ninja && cmake --build build
#   build/sdlpc --help
#
# The PC itself is esp32pc's (../esp32pc/components/ibmpc, platform
# independent, its own BIOS), the runtime sdlemu's (../sdlemu), the x86,
# the uPD765 and the OPL (emu8950) esp32emu's (../esp32emu): all four
# cloned side by side.
cmake_minimum_required(VERSION 3.20)
project(sdlpc C)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

set(ESP32PC_DIR "${CMAKE_CURRENT_LIST_DIR}/../esp32pc" CACHE PATH "esp32pc checkout: the PC")
if(NOT EXISTS "${ESP32PC_DIR}/components/ibmpc/include/pc.h")
    message(FATAL_ERROR "No esp32pc at ${ESP32PC_DIR}: clone github.com/rlucencic/esp32pc beside sdlpc")
endif()

add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../sdlemu" sdlemu)

file(GLOB PC_SOURCES CONFIGURE_DEPENDS "${ESP32PC_DIR}/components/ibmpc/*.c")
add_executable(sdlpc
    src/main.c
    src/settings.c
    ${PC_SOURCES})
target_include_directories(sdlpc PRIVATE
    src
    "${ESP32PC_DIR}/components/ibmpc/include"
    "${ESP32PC_DIR}/components/ibmpc")
sdlemu_add_cores(sdlpc x86 upd765 emu8950 diskspace)
# The web page's packer: dropped files and folders onto a FAT image
sdlemu_embed(sdlpc "${ESP32PC_DIR}/main/web/pcfiles.js" pcfiles_js)
target_link_libraries(sdlpc PRIVATE sdlemu)
target_compile_options(sdlpc PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-unused-result -Wno-unused-function)

install(TARGETS sdlpc)
