# SCHALT - Schaltungsrechner fuer Casio fx-CG50 (fxSDK + gint)
# Schaltung auf einem Punkteraster zeichnen, mit Rechenweg loesen.
# Nutzt Zahlen/Ausgabe aus ETLF1 (../etlf1/src/ecore.c), MESSAB (../messab/src/mcore.c) und QUADFKT (../src/core.c).
# Bauen:  fxsdk build-cg   ->  erzeugt SCHALT.g3a
cmake_minimum_required(VERSION 3.15)
project(SCHALT C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(schalt src/main.c src/score.c ../etlf1/src/ecore.c ../messab/src/mcore.c ../src/core.c)
target_compile_options(schalt PRIVATE -Wall -Wextra -Os -std=gnu11)
target_include_directories(schalt PRIVATE src ../etlf1/src ../messab/src ../src ../common)
target_link_libraries(schalt Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET schalt OUTPUT "SCHALT.g3a"
    NAME "Schaltung" ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)
endif()
