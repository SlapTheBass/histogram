cmake_minimum_required(VERSION 3.16)

project(histogram_project LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(HISTOGRAM_BUILD_APP "Build demo application" ON)
option(HISTOGRAM_BUILD_TESTS "Build unit tests" ON)

add_subdirectory(lib/ringBuffer)
add_subdirectory(lib/histogram)

if (HISTOGRAM_BUILD_APP)
    add_subdirectory(app)
endif()

if (HISTOGRAM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

find_program(CLANG_FORMAT_EXE clang-format)

if (CLANG_FORMAT_EXE)
    file(GLOB_RECURSE PROJECT_SOURCE_FILES
        ${CMAKE_SOURCE_DIR}/lib/ringBuffer/*.cpp
        ${CMAKE_SOURCE_DIR}/lib/ringBuffer/*.h
        ${CMAKE_SOURCE_DIR}/lib/histogram/*.cpp
        ${CMAKE_SOURCE_DIR}/lib/histogram/*.h
        ${CMAKE_SOURCE_DIR}/app/*.cpp
        ${CMAKE_SOURCE_DIR}/tests/*.cpp
    )

    add_custom_target(format
        COMMAND ${CLANG_FORMAT_EXE} -i ${PROJECT_SOURCE_FILES}
        COMMENT "Formatting source files with clang-format"
    )

    add_custom_target(formatCheck
        COMMAND ${CLANG_FORMAT_EXE} --dry-run --Werror ${PROJECT_SOURCE_FILES}
        COMMENT "Checking source formatting with clang-format"
    )
endif()

find_program(CLANG_TIDY_EXE clang-tidy)

if (CLANG_TIDY_EXE)
    add_custom_target(tidy
        COMMAND ${CLANG_TIDY_EXE}
            ${CMAKE_SOURCE_DIR}/lib/ringBuffer/src/ringBuffer.cpp
            ${CMAKE_SOURCE_DIR}/lib/histogram/src/histogram.cpp
            ${CMAKE_SOURCE_DIR}/app/main.cpp
            ${CMAKE_SOURCE_DIR}/tests/ringBufferTest.cpp
            ${CMAKE_SOURCE_DIR}/tests/histogramTest.cpp
            -p ${CMAKE_BINARY_DIR}
        COMMENT "Running clang-tidy"
    )
endif()

set(CHECK_DEPENDENCIES)

if (TARGET ringBufferTests)
    list(APPEND CHECK_DEPENDENCIES ringBufferTests)
endif()

if (TARGET histogramTests)
    list(APPEND CHECK_DEPENDENCIES histogramTests)
endif()

if (CLANG_FORMAT_EXE)
    list(APPEND CHECK_DEPENDENCIES formatCheck)
endif()

if (CLANG_TIDY_EXE)
    list(APPEND CHECK_DEPENDENCIES tidy)
endif()

add_custom_target(check
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
    DEPENDS ${CHECK_DEPENDENCIES}
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)