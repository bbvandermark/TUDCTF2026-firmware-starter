cmake_minimum_required(VERSION 3.16)

# Allow ESP-IDF to discover the firmware when opening the repository root.
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/ESP/main")
set(SDKCONFIG_DEFAULTS "${CMAKE_CURRENT_LIST_DIR}/ESP/sdkconfig.defaults")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(badge_firmware)
