cmake_minimum_required(VERSION 3.16)
project(vedit_cpp_panel LANGUAGES CXX)

set(VEDIT_SDK "${CMAKE_CURRENT_SOURCE_DIR}/vedit-plugin-sdk" CACHE PATH "Extracted VEdit SDK")
if(NOT EXISTS "${VEDIT_SDK}/include/vedit/plugin_v1.h")
    message(FATAL_ERROR "Extract the VEdit SDK or set -DVEDIT_SDK=/path/to/vedit-plugin-sdk")
endif()

add_library(vedit_cpp_panel SHARED cpp-panel/plugin.cpp)
target_include_directories(vedit_cpp_panel PRIVATE "${VEDIT_SDK}/include")
target_compile_features(vedit_cpp_panel PRIVATE cxx_std_17)
set_target_properties(vedit_cpp_panel PROPERTIES CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(vedit_cpp_panel PRIVATE -fno-gnu-unique)
endif()

add_executable(abi-smoke "${VEDIT_SDK}/tests/abi_smoke.cpp")
target_include_directories(abi-smoke PRIVATE "${VEDIT_SDK}/include")
target_compile_features(abi-smoke PRIVATE cxx_std_17)
target_link_libraries(abi-smoke PRIVATE ${CMAKE_DL_LIBS})
