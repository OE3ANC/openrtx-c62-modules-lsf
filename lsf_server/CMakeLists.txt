project(lsf_server)

file(GLOB SRCS src/*.c)
add_library(${PROJECT_NAME} ${SRCS})

target_include_directories(${PROJECT_NAME} PUBLIC src)

target_link_libraries(${PROJECT_NAME} PUBLIC urpc dbg)
