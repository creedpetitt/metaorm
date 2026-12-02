cmake_minimum_required(VERSION 3.25)

project(metaorm LANGUAGES CXX)

add_library(metaorm INTERFACE)
add_library(metaorm::metaorm ALIAS metaorm)

target_include_directories(metaorm INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:include>"
)

target_compile_features(metaorm INTERFACE cxx_std_26)

# Required by the project's current GCC reflection toolchain
target_compile_options(metaorm INTERFACE -freflection)

option(METAORM_BUILD_EXAMPLES "Build MetaORM examples" ${PROJECT_IS_TOP_LEVEL})
option(METAORM_BUILD_TESTS "Build MetaORM tests" ${PROJECT_IS_TOP_LEVEL})

if(METAORM_BUILD_EXAMPLES)
    add_executable(metaorm_reflection_example examples/reflection.cpp)
    target_link_libraries(metaorm_reflection_example PRIVATE metaorm::metaorm)

    add_executable(metaorm_create_table_example examples/create_table.cpp)
    target_link_libraries(metaorm_create_table_example PRIVATE metaorm::metaorm)
endif()

if(METAORM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
