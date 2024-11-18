
file(GLOB_RECURSE ARGPARSER_HEADERS *.hpp)
file(GLOB_RECURSE ARGPARSER_SOURCES *.cpp)

add_library(argparser ${ARGPARSER_HEADERS} ${ARGPARSER_SOURCES})

target_include_directories(argparser PUBLIC ${PROJECT_SOURCE_DIR})
