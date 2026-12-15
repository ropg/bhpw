# The bhpw app's main component: the watch service, beside the build-generated
# app_main and service registration (staging/spangap_init_dispatch.gen.cpp),
# written by spangap-inside from every staged straddle's services:/start:/init:
# declarations.
#
# Staging lives in the build dir. BUILD_DIR is read as a build property: it is
# the one spelling that holds in IDF's component-requirements pre-pass (a
# script-mode run, where CMAKE_SOURCE_DIR and CMAKE_BINARY_DIR mean nothing
# useful) as well as in the real configure.
idf_build_get_property(_build_dir BUILD_DIR)
include("${_build_dir}/staging/main_requires.cmake")

# Generated entry point. Guard on EXISTS so a raw idf.py invocation without
# staging still configures.
set(_INIT_DISPATCH "${_build_dir}/staging/spangap_init_dispatch.gen.cpp")
if(NOT EXISTS "${_INIT_DISPATCH}")
    set(_INIT_DISPATCH "")
endif()

# The radio/Wi-Fi/lwIP components do not register on the linux host target, and
# a REQUIRES on an unregistered component is fatal.
set(_IDF_REQ esp_event esp_timer json)
if(NOT IDF_TARGET STREQUAL "linux")
    list(APPEND _IDF_REQ driver esp_netif esp_wifi lwip)
endif()

idf_component_register(
    SRCS
        "bhpw_watch.cpp"
        "bhpw_display.cpp"
        ${_INIT_DISPATCH}
        ${SPANGAP_CONDITIONAL_SRCS}
    INCLUDE_DIRS "." ${SPANGAP_CONDITIONAL_INCLUDE_DIRS}
    REQUIRES
        ${SPANGAP_REQUIRES}
        ${_IDF_REQ}
)
