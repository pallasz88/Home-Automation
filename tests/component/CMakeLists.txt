find_package(httplib REQUIRED CONFIG)

add_executable(ha_infrastructure_component_tests curl_http_client_test.cpp)
target_compile_features(ha_infrastructure_component_tests PRIVATE cxx_std_20)
target_link_libraries(ha_infrastructure_component_tests PRIVATE
    ha::infrastructure
    httplib::httplib
    GTest::gtest_main
    project_coverage
    project_sanitizers
    project_warnings
)

set_property(TARGET ha_infrastructure_component_tests PROPERTY
    CXX_CLANG_TIDY
    "clang-tidy-19;--warnings-as-errors=*;--header-filter=^${CMAKE_SOURCE_DIR}/(src|tests)/"
)

include(GoogleTest)
gtest_discover_tests(ha_infrastructure_component_tests)
