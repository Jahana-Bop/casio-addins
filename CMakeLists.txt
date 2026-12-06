# QUADFKT - Add-in fuer Casio fx-CG50 (fxSDK + gint)
# Bauen:  fxsdk build-cg   ->  erzeugt QUADFKT.g3a
cmake_minimum_required(VERSION 3.15)
project(QUADFKT C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

set(SOURCES
  src/main.c
  src/core.c
)

add_executable(quadfkt ${SOURCES})
target_compile_options(quadfkt PRIVATE -Wall -Wextra -Os -std=gnu11)
target_include_directories(quadfkt PRIVATE src common)
target_link_libraries(quadfkt Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET quadfkt OUTPUT "QUADFKT.g3a"
    NAME "Quadfkt" ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)
endif()
