add_library(ringBuffer
    src/ringBuffer.cpp
)

add_library(ringBuffer::ringBuffer ALIAS ringBuffer)

target_include_directories(ringBuffer
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(ringBuffer
    PUBLIC
        cxx_std_17
)

if (MSVC)
    target_compile_options(ringBuffer PRIVATE /W4)
else()
    target_compile_options(ringBuffer PRIVATE -Wall -Wextra -Wpedantic)
endif()