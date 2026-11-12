# HALLO - Test-Add-in. Bauen: im Ordner hello "fxsdk build-cg" -> HALLO.g3a
cmake_minimum_required(VERSION 3.15)
project(HALLO C)

include(GenerateG3A)
include(Fxconv)
find_package(Gint 2.9 REQUIRED)

add_executable(hallo src/main.c)
target_compile_options(hallo PRIVATE -Wall -Wextra -Os -std=gnu11)
target_link_libraries(hallo Gint::Gint)

if("${FXSDK_PLATFORM_LONG}" STREQUAL fxCG50)
  generate_g3a(TARGET hallo OUTPUT "HALLO.g3a"
    NAME "Hallo" ICONS ${CMAKE_CURRENT_SOURCE_DIR}/../assets-cg/icon-uns.png
    ${CMAKE_CURRENT_SOURCE_DIR}/../assets-cg/icon-sel.png)
endif()
