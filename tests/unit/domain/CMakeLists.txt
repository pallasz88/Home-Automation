add_executable(ha_domain_tests
    device_id_test.cpp
    quantities_test.cpp
)
target_compile_features(ha_domain_tests PRIVATE cxx_std_20)
target_link_libraries(ha_domain_tests PRIVATE
    ha::core
    GTest::gtest_main
    project_coverage
    project_sanitizers
    project_warnings
)

set_property(TARGET ha_domain_tests PROPERTY
    CXX_CLANG_TIDY
    "clang-tidy-19;--warnings-as-errors=*;--header-filter=^${CMAKE_SOURCE_DIR}/(src|tests)/"
)

include(GoogleTest)
gtest_discover_tests(ha_domain_tests)
