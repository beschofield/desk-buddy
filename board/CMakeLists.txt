cmake_minimum_required(VERSION 3.16)
set(COMPONENTS main)  # build only what the buddy uses
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(desk_buddy)
