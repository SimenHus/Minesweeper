add_library(web STATIC
    src/WebServer.cpp
)

target_include_directories(web PUBLIC ${ASIO_INCLUDE_DIR})

target_compile_definitions(web PUBLIC
    ASIO_STANDALONE
    CROW_STATIC_DIRECTORY="static/"
    CROW_STATIC_ENDPOINT="/static/<path>"
    TEMPLATE_DIRECTORY="static/templates/"
)

target_link_libraries(web PRIVATE Crow::Crow)

# Make include folder publicly available
target_include_directories(web PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)