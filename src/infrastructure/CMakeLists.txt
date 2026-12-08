find_package(CURL REQUIRED CONFIG)
find_package(spdlog REQUIRED CONFIG)
find_package(nlohmann_json REQUIRED CONFIG)

add_library(ha_infrastructure STATIC
    src/curl_http_client.cpp
    src/device_config_loader.cpp
    src/shelly_gen3_client.cpp
)
add_library(ha::infrastructure ALIAS ha_infrastructure)

target_include_directories(ha_infrastructure PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_compile_features(ha_infrastructure PUBLIC cxx_std_20)
target_link_libraries(ha_infrastructure
    PUBLIC ha::core nlohmann_json::nlohmann_json
    PRIVATE CURL::libcurl spdlog::spdlog project_warnings project_sanitizers project_coverage
)

set_property(TARGET ha_infrastructure PROPERTY
    CXX_CLANG_TIDY
    "clang-tidy-19;--warnings-as-errors=*;--header-filter=^${CMAKE_SOURCE_DIR}/(src|tests)/"
)
