add_executable(ha_application_tests use_cases_test.cpp)
target_compile_features(ha_application_tests PRIVATE cxx_std_20)
target_link_libraries(ha_application_tests PRIVATE
    ha::application
    GTest::gmock_main
    project_coverage
    project_sanitizers
    project_warnings
)

set_property(TARGET ha_application_tests PROPERTY
    CXX_CLANG_TIDY
    "clang-tidy-19;--warnings-as-errors=*;--header-filter=^${CMAKE_SOURCE_DIR}/(src|tests)/"
)

include(GoogleTest)
gtest_discover_tests(ha_application_tests)
