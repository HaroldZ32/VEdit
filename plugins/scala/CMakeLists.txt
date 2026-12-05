if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  cmake_minimum_required(VERSION 3.25)
  project(VEditScalaPlugin LANGUAGES CXX)
  enable_testing()
  set(VEDIT_PLUGIN_SDK "" CACHE PATH "VEdit SDK root")
  if(NOT EXISTS "${VEDIT_PLUGIN_SDK}/include/vedit/plugin_v1.h")
    message(FATAL_ERROR "Pass -DVEDIT_PLUGIN_SDK=/path/to/vedit-plugin-sdk")
  endif()
  set(vedit_scala_include "${VEDIT_PLUGIN_SDK}/include")
else()
  set(vedit_scala_include "${PROJECT_SOURCE_DIR}/include")
endif()

add_library(vedit_scala_profile OBJECT profile.cpp)
target_compile_features(vedit_scala_profile PRIVATE cxx_std_20)
target_include_directories(vedit_scala_profile SYSTEM PRIVATE third_party/picojson)
set_target_properties(vedit_scala_profile PROPERTIES POSITION_INDEPENDENT_CODE ON
  CXX_EXTENSIONS OFF CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)

add_library(vedit_scala MODULE scala_plugin.cpp)
target_compile_features(vedit_scala PRIVATE cxx_std_20)
target_link_libraries(vedit_scala PRIVATE vedit_scala_profile)

add_executable(vedit-scala-profile-config profile_config.cpp)
target_compile_features(vedit-scala-profile-config PRIVATE cxx_std_20)
target_link_libraries(vedit-scala-profile-config PRIVATE vedit_scala_profile)
target_include_directories(vedit_scala PRIVATE "${vedit_scala_include}")
set_target_properties(vedit_scala PROPERTIES
  CXX_EXTENSIONS OFF
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN ON)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(vedit_scala PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
configure_file(plugin.json plugin.json COPYONLY)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  add_executable(vedit-scala-abi-test tests/core_abi_test.cpp)
  target_compile_features(vedit-scala-abi-test PRIVATE cxx_std_20)
  target_include_directories(vedit-scala-abi-test PRIVATE "${vedit_scala_include}")
  target_link_libraries(vedit-scala-abi-test PRIVATE ${CMAKE_DL_LIBS})
  add_dependencies(vedit-scala-abi-test vedit_scala)
  add_test(NAME vedit-scala-core-abi
    COMMAND vedit-scala-abi-test "$<TARGET_FILE:vedit_scala>" "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
  add_test(NAME vedit-scala-profile-launcher
    COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/tests/profile-launcher.sh"
                 "$<TARGET_FILE:vedit-scala-profile-config>")
endif()
