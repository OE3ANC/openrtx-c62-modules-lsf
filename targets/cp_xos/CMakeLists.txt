project(lsf_server)

add_library(lsf_server STATIC)

file(
    GLOB
    SRCS 
    ${LSF_ROOT_PATH}/lsf_server/src/ic_fence.c
    ${LSF_ROOT_PATH}/lsf_server/src/ic_allocator.c
    ${LSF_ROOT_PATH}/lsf_server/src/rpc_server.c
    ${LSF_ROOT_PATH}/lsf_server/src/ic_service.c
    ${LSF_ROOT_PATH}/lsf_server/src/ic_stream_producer.c

    ${LSF_ROOT_PATH}/ic_message/ic_message.c
    )
target_sources(lsf_server PRIVATE ${SRCS})

target_include_directories(lsf_server PUBLIC ../../lsf_server/src)
target_include_directories(lsf_server PUBLIC ${LSF_ROOT_PATH}/ic_message)

target_link_libraries(lsf_server PUBLIC urpc dbg)

if(CONFIG_LSF_OS_XOS)
target_compile_options(${PROJECT_NAME} PUBLIC -imacros${CMAKE_BINARY_DIR}/kconfig/include/generated/autoconf.h)
endif()
