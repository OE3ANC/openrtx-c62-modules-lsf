file(GLOB_RECURSE SOURCES ./src/ic_stream/*.c)
set(LSF_CLIENT_TARGET lsf_client)

add_library(${LSF_CLIENT_TARGET} INTERFACE)
target_sources(${LSF_CLIENT_TARGET} INTERFACE ${SOURCES})
target_include_directories(${LSF_CLIENT_TARGET} INTERFACE ./src/include)

target_compile_options(${LSF_CLIENT_TARGET} INTERFACE -Wno-unused-function)