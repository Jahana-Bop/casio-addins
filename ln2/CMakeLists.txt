# LF1 LN2 - Leistungsnachweis Nr. 2 (ET LF1) fuer Casio fx-CG50 (fxSDK + gint)
# Genau die Punkte vom Tafelbild. Nutzt die Rechnungen von ETLF1 (../etlf1/src/ecore.c),
# den Schaltungsrechner (../schalt, dessen main heisst hier schalt_main) und lcore.c.
# Bauen:  fxsdk build-cg   ->  erzeugt LN2.g3a
cmake_minimum_required(VERSION 3.15)
project(LN2 C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

set_source_files_properties(../schalt/src/main.c PROPERTIES COMPILE_DEFINITIONS "main=schalt_main")
add_executable(ln2 src/main.c src/lcore.c ../schalt/src/main.c ../schalt/src/score.c
               ../etlf1/src/ecore.c ../messab/src/mcore.c ../src/core.c)
target_compile_options(ln2 PRIVATE -Wall -Wextra -Os -std=gnu11)
target_include_directories(ln2 PRIVATE src ../schalt/src ../etlf1/src ../messab/src ../src ../common)
target_link_libraries(ln2 Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET ln2 OUTPUT "LN2.g3a"
    NAME "LF1 LN2" ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)
endif()
