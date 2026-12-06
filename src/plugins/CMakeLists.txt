find_package(LibArchive REQUIRED)
find_package(LibLZMA REQUIRED)

add_library(vedit_plugin_package STATIC
  package_discovery.cpp
  package_manifest.cpp
  package_graph.cpp)
target_compile_features(vedit_plugin_package PUBLIC cxx_std_17)
target_include_directories(vedit_plugin_package PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(vedit_plugin_package PUBLIC Qt6::Core)

add_executable(vedit-vepk
  vepk_main.cpp
  archive_tree.cpp
  package_install.cpp
  package_pack.cpp
  package_read.cpp
  xz_input.cpp)
target_link_libraries(vedit-vepk PRIVATE vedit_plugin_package LibArchive::LibArchive LibLZMA::LibLZMA)
install(TARGETS vedit-vepk RUNTIME DESTINATION bin)
add_test(NAME vedit-vepk-cli
  COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/vepk_test.sh" "$<TARGET_FILE:vedit-vepk>")

add_executable(vedit-vepk-archive-tree-test archive_tree_test.cpp archive_tree.cpp)
target_link_libraries(vedit-vepk-archive-tree-test PRIVATE vedit_plugin_package)
add_test(NAME vedit-vepk-archive-tree COMMAND vedit-vepk-archive-tree-test)
