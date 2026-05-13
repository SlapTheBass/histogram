add_library(histogram
    src/histogram.cpp
)

add_library(histogram::histogram ALIAS histogram)

target_include_directories(histogram
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(histogram
    PUBLIC
        cxx_std_17
)

if (MSVC)
    target_compile_options(histogram PRIVATE /W4)
else()
    target_compile_options(histogram PRIVATE -Wall -Wextra -Wpedantic)
endif()