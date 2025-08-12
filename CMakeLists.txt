cmake_minimum_required(VERSION 3.25 FATAL_ERROR)

# set up project
project(srcmatsearch
        DESCRIPTION "Search for Source engine models that reference a given material."
        VERSION 0.1.0
        HOMEPAGE_URL "https://github.com/craftablescience/srcmatsearch")
set(PROJECT_NAME_PRETTY "SrcMatSearch")
set(PROJECT_ORGANIZATION_NAME "craftablescience" CACHE STRING "" FORCE)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# add helpers
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/helpers")
include(CS_All)

# initial VS integration
cs_setup_vs_defaults(STARTUP_PROJECT "${PROJECT_NAME}")

# set common compile options
option(SRCMATSEARCH_USE_LTO "Compile ${PROJECT_NAME_PRETTY} with LTO/IPO" OFF)
cs_configure_defaults(SRCMATSEARCH_USE_LTO)

# external libraries
cs_include_directory(ext)

# srcmatsearch
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/src/Config.h.in" "${CMAKE_CURRENT_SOURCE_DIR}/src/Config.h")
add_executable(${PROJECT_NAME}
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Config.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Main.cpp")
cs_configure_target(${PROJECT_NAME} MANIFEST)
target_link_libraries(${PROJECT_NAME} PRIVATE argparse::argparse sourcepp::mdlpp sourcepp::steampp sourcepp::vpkpp)
