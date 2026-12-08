add_library(ha_application STATIC
    src/get_device_status.cpp
    src/get_energy_measurements.cpp
    src/list_devices.cpp
    src/turn_off_device.cpp
    src/turn_on_device.cpp
)
add_library(ha::application ALIAS ha_application)

target_include_directories(ha_application PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(ha_application PUBLIC cxx_std_20)
target_link_libraries(ha_application
    PUBLIC ha::core
    PRIVATE project_warnings project_sanitizers project_coverage
)

set_property(TARGET ha_application PROPERTY
    CXX_CLANG_TIDY
    "clang-tidy-19;--warnings-as-errors=*;--header-filter=^${CMAKE_SOURCE_DIR}/(src|tests)/"
)
