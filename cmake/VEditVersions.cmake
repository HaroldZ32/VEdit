# The container and release version matrix comes from scripts/versions-qt.env.
option(VEDIT_USE_HOST_DEPS "Allow compatible system libraries for native development" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(VEDIT_USE_HOST_DEPS)
  set(VEDIT_QT6_REQUIREMENT 6.8)
  set(VEDIT_KF6_REQUIREMENT 6.24)
  set(VEDIT_KTEXTEDITOR_REQUIREMENT ${VEDIT_KF6_REQUIREMENT})
  set(VEDIT_KSYNTAXHIGHLIGHTING_REQUIREMENT ${VEDIT_KF6_REQUIREMENT})
  set(VEDIT_TREE_SITTER_REQUIREMENT "tree-sitter>=0.25")
  message(STATUS "VEdit host minimums: Qt ${VEDIT_QT6_REQUIREMENT}, KF6 ${VEDIT_KF6_REQUIREMENT}, ${VEDIT_TREE_SITTER_REQUIREMENT}")
  return()
endif()

set(VEDIT_VERSIONS_FILE "${CMAKE_CURRENT_SOURCE_DIR}/scripts/versions-qt.env")
if(NOT EXISTS "${VEDIT_VERSIONS_FILE}")
  message(FATAL_ERROR
    "VEdit: ${VEDIT_VERSIONS_FILE} is missing. It is the single source of truth "
    "for the Qt6/KF6 version matrix; restore it before configuring.")
endif()

# Read `KEY="value"` (quotes optional) from the pinned env file.
function(vedit_pinned_version key out_var)
  file(STRINGS "${VEDIT_VERSIONS_FILE}" _lines REGEX "^${key}=")
  if(NOT _lines)
    message(FATAL_ERROR "VEdit: '${key}' is not pinned in ${VEDIT_VERSIONS_FILE}")
  endif()
  list(LENGTH _lines _count)
  if(NOT _count EQUAL 1)
    message(FATAL_ERROR "VEdit: '${key}' is pinned ${_count} times in ${VEDIT_VERSIONS_FILE}; expected exactly once")
  endif()
  string(REGEX REPLACE "^${key}=\"?([^\"]*)\"?$" "\\1" _value "${_lines}")
  if(_value STREQUAL "")
    message(FATAL_ERROR "VEdit: '${key}' is empty in ${VEDIT_VERSIONS_FILE}")
  endif()
  set(${out_var} "${_value}" PARENT_SCOPE)
endfunction()

foreach(_key IN ITEMS
    VEDIT_QT6_VERSION
    VEDIT_QT6_MIN_VERSION
    VEDIT_KF6_VERSION
    VEDIT_KF6_MIN_VERSION
    VEDIT_KF6_REQUIRED_QT_VERSION
    VEDIT_KTEXTEDITOR_VERSION
    VEDIT_KSYNTAXHIGHLIGHTING_VERSION
    VEDIT_TREE_SITTER_VERSION
    VEDIT_QT6_DISTRO
    VEDIT_QT6_DISTRO_GLIBC_MIN
    VEDIT_QT6_MIN_KERNEL)
  vedit_pinned_version(${_key} _pinned)
  set(${_key} "${_pinned}" CACHE INTERNAL "pinned by scripts/versions-qt.env")
endforeach()

# The floors are product requirements (C5): KF6 starts at Qt >= 6.5. The locked
# matrix must stay above them; if a future edit breaks that, fail here instead of
# discovering it during a release.
if(VEDIT_QT6_VERSION VERSION_LESS VEDIT_QT6_MIN_VERSION)
  message(FATAL_ERROR "VEdit: locked Qt ${VEDIT_QT6_VERSION} is below the C5 floor ${VEDIT_QT6_MIN_VERSION}")
endif()
if(VEDIT_KF6_VERSION VERSION_LESS VEDIT_KF6_MIN_VERSION)
  message(FATAL_ERROR "VEdit: locked KF6 ${VEDIT_KF6_VERSION} is below the C5 floor ${VEDIT_KF6_MIN_VERSION}")
endif()

set(VEDIT_QT6_REQUIREMENT ${VEDIT_QT6_VERSION} EXACT)
set(VEDIT_KF6_REQUIREMENT ${VEDIT_KF6_VERSION} EXACT)
set(VEDIT_KTEXTEDITOR_REQUIREMENT ${VEDIT_KTEXTEDITOR_VERSION} EXACT)
set(VEDIT_KSYNTAXHIGHLIGHTING_REQUIREMENT ${VEDIT_KSYNTAXHIGHLIGHTING_VERSION} EXACT)
set(VEDIT_TREE_SITTER_REQUIREMENT "tree-sitter=${VEDIT_TREE_SITTER_VERSION}")

message(STATUS "VEdit container version matrix (scripts/versions-qt.env):")
message(STATUS "  distro:            ${VEDIT_QT6_DISTRO} build image, glibc >= ${VEDIT_QT6_DISTRO_GLIBC_MIN} (kernel baseline ${VEDIT_QT6_MIN_KERNEL})")
message(STATUS "  Qt6:               ${VEDIT_QT6_VERSION} (floor ${VEDIT_QT6_MIN_VERSION})")
message(STATUS "  KF6:               ${VEDIT_KF6_VERSION} (floor ${VEDIT_KF6_MIN_VERSION}, upstream needs Qt >= ${VEDIT_KF6_REQUIRED_QT_VERSION})")
message(STATUS "  KTextEditor:       ${VEDIT_KTEXTEDITOR_VERSION}")
message(STATUS "  KSyntaxHighlighting: ${VEDIT_KSYNTAXHIGHLIGHTING_VERSION}")
message(STATUS "  tree-sitter:       ${VEDIT_TREE_SITTER_VERSION}")
