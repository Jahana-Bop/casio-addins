# ETLF5 - ET Lernfeld 5 (Magnetfeld, Arbeit, Energie, Leistung) fuer Casio fx-CG50 (fxSDK + gint)
# Nutzt Zahlen/Ausgabe aus ETLF1 (../etlf1/src/ecore.c), MESSAB (../messab/src/mcore.c) und QUADFKT (../src/core.c).
# Bauen:  fxsdk build-cg   ->  erzeugt ETLF5.g3a
cmake_minimum_required(VERSION 3.15)
project(ETLF5 C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(etlf5 src/main.c src/e5core.c ../etlf1/src/ecore.c ../messab/src/mcore.c ../src/core.c)
target_compile_options(etlf5 PRIVATE -Wall -Wextra -Os -std=gnu11)
target_include_directories(etlf5 PRIVATE src ../etlf1/src ../messab/src ../src ../common)
target_link_libraries(etlf5 Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET etlf5 OUTPUT "ETLF5.g3a"
    NAME "ET LF5" ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)
endif()
