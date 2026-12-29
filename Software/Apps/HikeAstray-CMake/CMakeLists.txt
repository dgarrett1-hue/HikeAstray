# HikeAstray -- HikingLVGL with a route to follow: the user copies GPX
# files to the app's Routes folder, picks one, and is warned off the route.
cmake_minimum_required(VERSION 3.21)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/build")

# App configuration
set(APP_NAME "HikeAstray")
set(APP_USER_NAME "HikeAstray")   # the watch shows at most 15 characters
set(APP_FILE_NAME "HikeAstray")
set(APP_TYPE "Activity")
# The service starts with the watch and creates the Routes folder, so that it is
# there before the app is first opened. It exits after 5 s with no GUI.
set(APP_AUTOSTART On)
set(DEV_ID "UNA")
set(APP_ID "338DFC4BC9933482")
set(RESOURCES_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../../Resources")
set(OUTPUT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../../Output")
set(LIBS_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../../Libs")
set(GUI_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../LVGL-GUI")

if("$ENV{UNA_SDK}" STREQUAL "")
    message(FATAL_ERROR "UNA_SDK environment variable is not set. Point it at the SDK root.")
endif()

# Includes all build steps and required tools
# Sets toolchain before project
include($ENV{UNA_SDK}/cmake/una-app.cmake)

# Includes sets: SCRIPTS_PATH,
# UNA_SDK_SOURCES_COMMON, UNA_SDK_SOURCES_SERVICE, UNA_SDK_SOURCES_GUI_LVGL,
# UNA_SDK_INCLUDE_DIRS_COMMON, UNA_SDK_INCLUDE_DIRS_SERVICE, UNA_SDK_INCLUDE_DIRS_GUI_LVGL,
# UNA_SDK_DEFINES_GUI_LVGL
include($ENV{UNA_SDK}/cmake/una-sdk.cmake)

# Includes LIBS_SOURCES, LIBS_INCLUDE_DIRS
include(${LIBS_PATH}/libs.cmake)

# Includes GUI_APP_SOURCES, GUI_APP_INCLUDE_DIRS
include(${GUI_PATH}/lvgl-gui.cmake)

project(${APP_NAME})

# Set up version. The project has no git tags to read it from: raise it here for
# each release (or configure with -DBUILD_VERSION=A.B.C).
if(NOT DEFINED BUILD_VERSION)
    set(BUILD_VERSION "1.0.0")
endif()
una_app_setup_version(BUILD_VERSION ${CMAKE_CURRENT_SOURCE_DIR})

# Build service
set(SERVICE_SOURCES
    ${LIBS_SOURCES}
    ${UNA_SDK_SOURCES_COMMON}
    ${UNA_SDK_SOURCES_SERVICE}
)
set(SERVICE_INCLUDE_DIRS
    ${LIBS_INCLUDE_DIRS}
    ${UNA_SDK_INCLUDE_DIRS_COMMON}
    ${UNA_SDK_INCLUDE_DIRS_SERVICE}
)
una_app_build_service(${APP_NAME}Service.elf)

# Build GUI (LVGL)
set(GUI_SOURCES
    ${GUI_APP_SOURCES}
    ${UNA_SDK_SOURCES_COMMON}
    ${UNA_SDK_SOURCES_GUI_LVGL}
    # The GUI reads the variant config directly (screen titles), so it
    # needs the reader and its JSON machinery in this link too.
    ${UNA_SDK_SOURCES_VARIANT}
    ${UNA_SDK_SOURCES_JSON}
)
set(GUI_INCLUDE_DIRS
    ${LIBS_INCLUDE_DIRS}
    ${UNA_SDK_INCLUDE_DIRS_COMMON}
    ${UNA_SDK_INCLUDE_DIRS_GUI_LVGL}
    ${UNA_SDK_INCLUDE_DIRS_JSON}
    ${GUI_APP_INCLUDE_DIRS}
)
set(GUI_COMPILE_DEFINITIONS
    ${UNA_SDK_DEFINES_GUI_LVGL}
    BUILD_VERSION="${BUILD_VERSION}"   # for the About page
    "LV_MEM_SIZE=(56U*1024U)"   # the SDK's 40 KB leaves little to spare
)
# LVGL's software renderer recurses deeper than TouchGFX; give the GUI task
# more stack than the 10 KB default.
set(GUI_STACK_SIZE "24*1024")
una_app_build_gui(${APP_NAME}GUI.elf)

# Build the complete app using SDK functions
una_app_build_app()

# The packer puts the version in the file name. Give the finished app its plain
# name, in a folder ready to copy to Apps/ on the watch.
add_custom_target(${APP_NAME}Package ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${OUTPUT_PATH}/${APP_FILE_NAME}
    COMMAND ${CMAKE_COMMAND} -E rename
            ${OUTPUT_PATH}/${APP_FILE_NAME}_${BUILD_VERSION}.uapp
            ${OUTPUT_PATH}/${APP_FILE_NAME}/${APP_FILE_NAME}.uapp
    COMMAND ${CMAKE_COMMAND} -E copy
            ${CMAKE_CURRENT_SOURCE_DIR}/../../../LICENSE
            ${CMAKE_CURRENT_SOURCE_DIR}/../../../THIRD-PARTY-NOTICES.txt
            ${OUTPUT_PATH}/${APP_FILE_NAME}
    COMMENT "Packaging ${APP_FILE_NAME}/${APP_FILE_NAME}.uapp"
)
add_dependencies(${APP_NAME}Package ${APP_NAME}App)
