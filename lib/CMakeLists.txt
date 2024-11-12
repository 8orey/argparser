
file(GLOB ARGPARSER_HEADERS *.hpp)
file(GLOB ARGPARSER_SOURCES *.cpp)

add_library(argparser ${ARGPARSER_HEADERS} ${ARGPARSER_SOURCES})

target_include_directories(argparser PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
