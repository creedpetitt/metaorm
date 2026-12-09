cmake_minimum_required(VERSION 4.2.0)

project(metaorm LANGUAGES CXX)

option(METAORM_BUILD_TESTS "Build MetaORM tests" ${PROJECT_IS_TOP_LEVEL})
option(METAORM_ENABLE_POSTGRES "Enable PostgreSQL backend using libpq" OFF)
option(METAORM_ENABLE_SQLITE3 "Enable SQLite3 backend using sqlite3" OFF)

add_library(metaorm
    src/database.cpp
    src/result.cpp
)
add_library(metaorm::metaorm ALIAS metaorm)

target_include_directories(metaorm
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:include>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_compile_features(metaorm PUBLIC cxx_std_26)

# Required by the project's current GCC reflection toolchain
target_compile_options(metaorm PUBLIC -freflection)

if(METAORM_ENABLE_POSTGRES)
    find_package(PostgreSQL REQUIRED)
    target_sources(metaorm PRIVATE
        src/postgres/pg_connection.cpp
        src/postgres/pg_result.cpp
    )
    target_link_libraries(metaorm PRIVATE PostgreSQL::PostgreSQL)
    target_compile_definitions(metaorm PRIVATE METAORM_HAS_POSTGRES=1)
endif()

if(METAORM_ENABLE_SQLITE3)
    find_package(SQLite3 REQUIRED)
    target_sources(metaorm PRIVATE
        src/sqlite3/sqlite_connection.cpp
        src/sqlite3/sqlite_result.cpp
    )
    target_link_libraries(metaorm PRIVATE SQLite3::SQLite3)
    target_compile_definitions(metaorm PRIVATE METAORM_HAS_SQLITE3=1)
endif()

if(METAORM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
