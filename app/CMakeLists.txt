add_executable(histogramApp
    main.cpp
)

target_link_libraries(histogramApp
    PRIVATE
        histogram::histogram
        ringBuffer::ringBuffer
)