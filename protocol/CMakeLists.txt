set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/v1.json")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/v1.json" VEDIT_PLUGIN_CATALOG)
configure_file(plugin_catalog.h.in plugin_catalog.h @ONLY)
unset(VEDIT_PLUGIN_CATALOG)

add_library(vedit_plugin_wire STATIC plugin_wire.cpp)
target_compile_features(vedit_plugin_wire PUBLIC cxx_std_17)
target_include_directories(vedit_plugin_wire PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}"
  PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(vedit_plugin_wire PUBLIC Qt6::Core)

add_executable(vedit-plugin-wire-catalog-test plugin_wire_test.cpp)
target_link_libraries(vedit-plugin-wire-catalog-test PRIVATE vedit_plugin_wire)
add_test(NAME vedit-plugin-wire-catalog COMMAND vedit-plugin-wire-catalog-test)
