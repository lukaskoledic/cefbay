cmake_minimum_required(VERSION 3.16)
project(EFB LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64")
# X-Plane SDK path - defaults to this starter's SDK folder
if(DEFINED ENV{XPLANE_SDK_DIR})
  set(XPLANE_SDK_DIR "$ENV{XPLANE_SDK_DIR}")
else()
  set(XPLANE_SDK_DIR "${CMAKE_SOURCE_DIR}/SDK")
endif()

set(XPLANE_HEADERS_DIR "${XPLANE_SDK_DIR}/CHeaders")
set(XPLANE_MAC_FRAMEWORKS_DIR "${XPLANE_SDK_DIR}/Libraries/Mac")

if(NOT IS_DIRECTORY "${XPLANE_HEADERS_DIR}")
  message(FATAL_ERROR "X-Plane SDK headers not found at ${XPLANE_HEADERS_DIR}. Set XPLANE_SDK_DIR environment variable.")
endif()

# Preprocessor defines for X-Plane SDK 4.4.0 on macOS
add_compile_definitions(
  APL=1
  XPLM200
  XPLM210
  XPLM300
  XPLM400
  XPLM410
  XPLM430
  XPLM440
)

# Source files
add_library(EFB MODULE
  src/plugin.cpp
)

# X-Plane loads macOS plugins as .xpl modules.
set_target_properties(EFB PROPERTIES
  PREFIX ""
  OUTPUT_NAME "EFB"
  SUFFIX ".xpl"
)

# Include directories
target_include_directories(EFB PRIVATE
  "${XPLANE_HEADERS_DIR}"
  "${XPLANE_HEADERS_DIR}/XPLM"
  "${XPLANE_HEADERS_DIR}/Widgets"
  "${XPLANE_HEADERS_DIR}/Wrappers"
)

# Link XPLM framework on macOS
if(APPLE)
  find_library(XPLM_FRAMEWORK XPLM
    PATHS "${XPLANE_MAC_FRAMEWORKS_DIR}"
    NO_DEFAULT_PATH
  )
  if(NOT XPLM_FRAMEWORK)
    message(FATAL_ERROR "XPLM.framework not found at ${XPLANE_MAC_FRAMEWORKS_DIR}")
  endif()
  target_link_libraries(EFB PRIVATE "${XPLM_FRAMEWORK}")
endif()

