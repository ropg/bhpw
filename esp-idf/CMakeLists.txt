cmake_minimum_required(VERSION 3.16)

# Pick up the spangap straddles staged by `spangap build` into the build dir's
# staging/components/<short>/. Set BEFORE the bootstrap include so the
# project's component layout is known by the time ESP-IDF processes it. Guarded
# by EXISTS so a raw `idf.py` invocation without the CLI doesn't error on a
# missing dir.
if(EXISTS "${CMAKE_BINARY_DIR}/staging/components")
    list(APPEND EXTRA_COMPONENT_DIRS "${CMAKE_BINARY_DIR}/staging/components")
    # A straddle may bundle vendored sub-components in its own
    # `esp-idf/components/<x>/` subdir (spangap-core's spanfs).
    # EXTRA_COMPONENT_DIRS doesn't recurse, so add each present
    # `staging/components/<straddle>/components/` to the search path explicitly.
    file(GLOB _nested_dirs "${CMAKE_BINARY_DIR}/staging/components/*/components")
    foreach(_d IN LISTS _nested_dirs)
        if(IS_DIRECTORY "${_d}")
            list(APPEND EXTRA_COMPONENT_DIRS "${_d}")
        endif()
    endforeach()
endif()

# spangap-core's bootstrap runs pre-project (before ESP-IDF starts component
# discovery), so the consumer points at the file directly: the build dir's
# staging/components/spangap-core/ (populated by `spangap build` before idf.py),
# else managed_components/ (registry pickup), else the workspace sibling.
if(EXISTS "${CMAKE_BINARY_DIR}/staging/components/spangap-core/cmake/bootstrap.cmake")
    include("${CMAKE_BINARY_DIR}/staging/components/spangap-core/cmake/bootstrap.cmake")
elseif(EXISTS "${CMAKE_SOURCE_DIR}/managed_components/spangap__spangap-core/cmake/bootstrap.cmake")
    include("${CMAKE_SOURCE_DIR}/managed_components/spangap__spangap-core/cmake/bootstrap.cmake")
elseif(EXISTS "${CMAKE_SOURCE_DIR}/../../spangap-core/esp-idf/cmake/bootstrap.cmake")
    include("${CMAKE_SOURCE_DIR}/../../spangap-core/esp-idf/cmake/bootstrap.cmake")
else()
    message(FATAL_ERROR
        "spangap-core bootstrap.cmake not found. Looked in:\n"
        "  ${CMAKE_BINARY_DIR}/staging/components/spangap-core/cmake/bootstrap.cmake\n"
        "  ${CMAKE_SOURCE_DIR}/managed_components/spangap__spangap-core/cmake/bootstrap.cmake\n"
        "  ${CMAKE_SOURCE_DIR}/../../spangap-core/esp-idf/cmake/bootstrap.cmake\n"
        "Run `spangap build` to populate staging/, or check that "
        "the spangap-core straddle is checked out at ../../spangap-core.")
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# The component manager's lock records the target, so it lives with the target's build.
idf_build_set_property(DEPENDENCIES_LOCK "${CMAKE_BINARY_DIR}/dependencies.lock")
project(bhpw)

# The browser SPA and the data image live beside esp-idf/ in the straddle.
spangap_browser_build("${CMAKE_SOURCE_DIR}/../web-interface")
# Tracked /fixed files (webroot/WELCOME.md, the home page, which overrides the
# viewer straddle's generic one). Registered after project(), so this dir merges
# after every staged straddle's own SPANGAP_EXTRA_DATA_DIRS entry and wins
# collisions.
set_property(GLOBAL APPEND PROPERTY SPANGAP_EXTRA_DATA_DIRS
            "${CMAKE_SOURCE_DIR}/data")
spangap_create_factory_image(DATA_DIR "${CMAKE_SOURCE_DIR}/../data")
