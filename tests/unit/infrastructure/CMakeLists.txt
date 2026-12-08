find_package(nlohmann_json REQUIRED CONFIG)

add_executable(ha_infrastructure_tests device_config_loader_test.cpp shelly_gen3_client_test.cpp)
target_compile_features(ha_infrastructure_tests PRIVATE cxx_std_20)
target_link_libraries(ha_infrastructure_tests PRIVATE
    ha::infrastructure
    GTest::gmock_main
    nlohmann_json::nlohmann_json
    project_coverage
    project_sanitizers
    project_warnings
)

set_property(TARGET ha_infrastructure_tests PROPERTY
    CXX_CLANG_TIDY
    "clang-tidy-19;--warnings-as-errors=*;--header-filter=^${CMAKE_SOURCE_DIR}/(src|tests)/"
)

include(GoogleTest)
gtest_discover_tests(ha_infrastructure_tests)
