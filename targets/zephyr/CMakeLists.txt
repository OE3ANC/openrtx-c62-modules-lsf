

zephyr_library()

# lsf only support client for zephyr now
zephyr_library_sources(
    ${LSF_ROOT_PATH}/lsf_client/src/ic_allocator.c
    ${LSF_ROOT_PATH}/lsf_client/src/ic_fence.c
    ${LSF_ROOT_PATH}/lsf_client/src/ic_property.c
    ${LSF_ROOT_PATH}/lsf_client/src/ic_proxy.c
    ${LSF_ROOT_PATH}/lsf_client/src/ic_stream_consumer.c
    ${LSF_ROOT_PATH}/lsf_client/src/lsf.c
    ${LSF_ROOT_PATH}/lsf_client/src/rpc_client.c
    ${LSF_ROOT_PATH}/lsf_client/src/variant.c
    )
    
zephyr_library_include_directories(${LSF_ROOT_PATH}/lsf_client/include)
zephyr_library_include_directories(${LSF_ROOT_PATH}/lsf_client/src)
zephyr_library_include_directories(./)

add_subdirectory(./port)
add_subdirectory(./urpc)
