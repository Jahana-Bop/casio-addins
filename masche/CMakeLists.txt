# MASCHE - Add-in fuer Casio fx-CG50 (fxSDK + gint)
# Bauen:  fxsdk build-cg   ->  erzeugt MASCHE.g3a
cmake_minimum_required(VERSION 3.15)
project(MASCHE C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

set(SOURCES
  src/main.c
  src/mcore.c
)

add_executable(masche ${SOURCES})
target_compile_options(masche PRIVATE -Wall -Wextra -Os -std=gnu11)
target_include_directories(masche PRIVATE src ../common)
target_link_libraries(masche Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET masche OUTPUT "MASCHE.g3a"
    NAME "Masche" ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)
endif()
