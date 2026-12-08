find_package(tl-expected REQUIRED CONFIG)

add_library(ha_core STATIC
    src/error.cpp
    src/device_id.cpp
)
add_library(ha::core ALIAS ha_core)

target_include_directories(ha_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(ha_core PUBLIC cxx_std_20)
target_link_libraries(ha_core
    PUBLIC tl::expected
    PRIVATE project_warnings project_sanitizers project_coverage
)

set_property(TARGET ha_core PROPERTY
    CXX_CLANG_TIDY
    "clang-tidy-19;--warnings-as-errors=*;--header-filter=^${CMAKE_SOURCE_DIR}/(src|tests)/"
)
