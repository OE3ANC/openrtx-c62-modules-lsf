

zephyr_library()

# lsf only support client for zephyr now
zephyr_library_sources(
    ${LSF_ROOT_PATH}/lsf_client/src/ic_allocator.c
    # ${LSF_ROOT_PATH}/lsf_client/src/ic_fence.c
    ${LSF_ROOT_PATH}/lsf_client/src/ic_property.c
    ${LSF_ROOT_PATH}/lsf_client/src/ic_proxy.c
    ${LSF_ROOT_PATH}/lsf_client/src/ic_stream_consumer.c
    ${LSF_ROOT_PATH}/lsf_client/src/lsf.c
    ${LSF_ROOT_PATH}/lsf_client/src/rpc_client.c
    ${LSF_ROOT_PATH}/lsf_client/src/variant.c

    ${LSF_ROOT_PATH}/ic_message/ic_message.c
    )
    
zephyr_include_directories(${LSF_ROOT_PATH}/lsf_client/include)
zephyr_include_directories(${LSF_ROOT_PATH}/ic_message)
zephyr_include_directories(${LSF_ROOT_PATH}/lsf_client/src)
zephyr_include_directories(./urpc)
zephyr_include_directories(./)


add_subdirectory(./port)
add_subdirectory(./urpc)
# add_subdirectory(./ic_stream)
