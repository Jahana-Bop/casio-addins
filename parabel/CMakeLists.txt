# PARABEL - Mathe-Trainingsspiel fuer Casio fx-CG50 (fxSDK + gint)
# Bauen:  fxsdk build-cg   ->  erzeugt PARABEL.g3a
cmake_minimum_required(VERSION 3.15)
project(PARABEL C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(parabel src/main.c src/mathcore.c)
target_compile_options(parabel PRIVATE -Wall -Wextra -Os -std=gnu11)
target_include_directories(parabel PRIVATE src ../common)
target_link_libraries(parabel Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET parabel OUTPUT "PARABEL.g3a"
    NAME "Parabel" ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)
endif()
