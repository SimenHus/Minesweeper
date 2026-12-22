add_library(board STATIC
    src/Board.cpp
)

# Make include folder publicly available
target_include_directories(board PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)