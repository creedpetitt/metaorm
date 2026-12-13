include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(metaorm_test
        unit/insert_test.cpp
        unit/parameter_test.cpp
        unit/remove_test.cpp
        unit/select_test.cpp
        unit/update_test.cpp
)

target_include_directories(metaorm_test
    PRIVATE
        "${PROJECT_SOURCE_DIR}/src"
)

target_link_libraries(metaorm_test
    PRIVATE
        metaorm::metaorm
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(metaorm_test)
