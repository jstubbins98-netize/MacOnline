# MacOnline! - build with the Retro68 cross compiler for 68K Macs.
#
#   mkdir build && cd build
#   cmake .. -DCMAKE_TOOLCHAIN_FILE=<Retro68-build>/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake
#   make
#
# Produces MacOnline.raw.bin (flat 68000 image) alongside the Finder builds.

cmake_minimum_required(VERSION 3.13)
project(MacOnline C)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Retro68")
    message(FATAL_ERROR "Use the m68k-apple-macos Retro68 toolchain; see README.md")
endif()

add_library(MacOnlineObjects OBJECT
    src/main.c
    src/internet.c
    src/term.c
    src/serial.c
    src/settings.c
    src/capture.c
    src/xmodem.c
    src/receive.c
    src/send.c
)
target_compile_options(MacOnlineObjects PRIVATE -m68000 -Os -ffunction-sections -Wall)

# Elf2Mac writes the flat CODE 1 payload directly, without MacBinary,
# a resource map or a segment header. Do not run Rez on this target.
add_executable(MacOnline_raw $<TARGET_OBJECTS:MacOnlineObjects>)
set_target_properties(MacOnline_raw PROPERTIES OUTPUT_NAME "MacOnline.raw" SUFFIX ".bin")
target_link_options(MacOnline_raw PRIVATE -m68000 -Wl,--gc-sections,--mac-flat)

add_application(MacOnline
    MacOnline.r
    TYPE "APPL"
    CREATOR "MOnl"
)

# add_application resolves its arguments as paths before generator expansion.
target_sources(MacOnline PRIVATE $<TARGET_OBJECTS:MacOnlineObjects>)
target_link_options(MacOnline PRIVATE -m68000 -Wl,--gc-sections,--mac-single)

# The original 64K ROM machines need MFS rather than Retro68's 800K HFS disk.
find_package(Python3 3.6 REQUIRED COMPONENTS Interpreter)
set(MFS_WRITER "${CMAKE_CURRENT_SOURCE_DIR}/tools/make_mfs.py")
add_custom_command(
    OUTPUT MacOnline-400K.dsk
    COMMAND "${Python3_EXECUTABLE}" "${MFS_WRITER}" MacOnline.bin MacOnline-400K.dsk
    DEPENDS MacOnline.bin "${MFS_WRITER}"
    VERBATIM
)
add_custom_target(MacOnline_400K ALL DEPENDS MacOnline-400K.dsk)
# Serialize the two consumers of Retro68's MacBinary rule on parallel Make builds.
add_dependencies(MacOnline_400K MacOnline_APPL)
