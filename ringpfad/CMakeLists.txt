# RINGPFAD - Action-Roguelite fuer Casio fx-CG50 (fxSDK + gint)
# Bauen:  fxsdk build-cg   ->  erzeugt RINGPFAD.g3a
cmake_minimum_required(VERSION 3.15)
project(RINGPFAD C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(ringpfad src/main.c src/rpgcore.c)
target_compile_options(ringpfad PRIVATE -Wall -Wextra -Os -std=gnu11)
target_include_directories(ringpfad PRIVATE src)
target_link_libraries(ringpfad Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET ringpfad OUTPUT "RINGPFAD.g3a"
    NAME "Ringpfad" ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)
endif()
