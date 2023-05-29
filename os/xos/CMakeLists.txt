project(lsf_server)

add_library(lsf_server STATIC)

file(GLOB SRCS ../../lsf_server/src/*.c)
target_sources(lsf_server PRIVATE ${SRCS})

target_include_directories(lsf_server PUBLIC ../../lsf_server/src)

target_link_libraries(lsf_server PUBLIC urpc dbg)
