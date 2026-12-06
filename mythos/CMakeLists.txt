# MYTHOS - ASCII-Art-Kampfspiel mit Mathe-Aufgaben fuer Casio fx-CG50 (fxSDK + gint)
# Nutzt den Aufgaben-Generator von PARABEL (../parabel/src/mathcore.c).
# Bauen:  fxsdk build-cg   ->  erzeugt MYTHOS.g3a
cmake_minimum_required(VERSION 3.15)
project(MYTHOS C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(mythos src/main.c ../parabel/src/mathcore.c)
target_compile_options(mythos PRIVATE -Wall -Wextra -Os -std=gnu11)
target_include_directories(mythos PRIVATE src ../parabel/src ../common)
target_link_libraries(mythos Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET mythos OUTPUT "MYTHOS.g3a"
    NAME "Mythos" ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)
endif()
