# MESSAB - Messabweichung und Messunsicherheit fuer Casio fx-CG50 (fxSDK + gint)
# Nutzt den Zahlen-Leser und die Ausgabezeilen von QUADFKT (../src/core.c).
# Bauen:  fxsdk build-cg   ->  erzeugt MESSAB.g3a
cmake_minimum_required(VERSION 3.15)
project(MESSAB C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(messab src/main.c src/mcore.c ../src/core.c)
target_compile_options(messab PRIVATE -Wall -Wextra -Os -std=gnu11)
target_include_directories(messab PRIVATE src ../src ../common)
target_link_libraries(messab Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET messab OUTPUT "MESSAB.g3a"
    NAME "Messab" ICONS assets-cg/icon-uns.png assets-cg/icon-sel.png)
endif()
