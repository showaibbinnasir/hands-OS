cmake_minimum_required(VERSION 3.22)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
file(STRINGS main/plat.h _v REGEX "define OS_VERSION")
string(REGEX MATCH "[0-9]+\\.[0-9]+\\.[0-9]+" PROJECT_VER "${_v}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS main/plat.h)
# LVGL picks up our faster blending code from here
idf_build_set_property(COMPILE_OPTIONS "-I${CMAKE_CURRENT_LIST_DIR}/main/fast" APPEND)
idf_build_set_property(C_COMPILE_OPTIONS "-includehxs_fast.h" APPEND)
project(hands_os)
