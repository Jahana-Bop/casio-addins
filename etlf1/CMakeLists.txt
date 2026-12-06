# ETLF1 - ET Grundlagen (Lernfeld 1) fuer Casio fx-CG50 (fxSDK + gint)
# Nutzt Zahlen-Leser/Format aus MESSAB (../messab/src/mcore.c) und out_t aus QUADFKT (../src/core.c).
# Bauen:  fxsdk build-cg   ->  erzeugt ETLF1.g3a
cmake_minimum_required(VERSION 3.15)
project(ETLF1 C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(etlf1 src/main.c src/ecore.c ../messab/src/mcore.c ../src/core.c)
target_compile_options(etlf1 PRIVATE -Wall -Wextra -Os -std=gnu11)
target_include_directories(etlf1 PRIVATE src ../messab/src ../src ../common)
target_link_libraries(etlf1 Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET etlf1 OUTPUT "ETLF1.g3a"
    NAME "ET LF1" ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)
endif()
