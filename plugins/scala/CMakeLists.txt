if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  cmake_minimum_required(VERSION 3.25)
  project(VEditScalaPlugin LANGUAGES CXX)
  enable_testing()
endif()

add_library(vedit_scala MODULE scala_plugin.cpp)
target_compile_features(vedit_scala PRIVATE cxx_std_20)
target_include_directories(vedit_scala PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../include")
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
  target_include_directories(vedit-scala-abi-test PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../../include")
  target_link_libraries(vedit-scala-abi-test PRIVATE ${CMAKE_DL_LIBS})
  add_dependencies(vedit-scala-abi-test vedit_scala)
  add_test(NAME vedit-scala-core-abi
    COMMAND vedit-scala-abi-test "$<TARGET_FILE:vedit_scala>")
endif()
