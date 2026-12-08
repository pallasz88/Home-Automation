add_executable(ha_smoke_tests unit/smoke_test.cpp)
target_compile_features(ha_smoke_tests PRIVATE cxx_std_20)
target_link_libraries(ha_smoke_tests PRIVATE
    GTest::gtest_main
    project_coverage
    project_sanitizers
    project_warnings
)

set_property(TARGET ha_smoke_tests PROPERTY
    CXX_CLANG_TIDY
    "clang-tidy-19;--warnings-as-errors=*;--header-filter=^${CMAKE_SOURCE_DIR}/(src|tests)/"
)

include(GoogleTest)
gtest_discover_tests(ha_smoke_tests)

add_subdirectory(unit/domain)
add_subdirectory(unit/application)
add_subdirectory(component)
add_subdirectory(unit/infrastructure)
