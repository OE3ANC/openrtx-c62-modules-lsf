# SPDX-License-Identifier: Apache-2.0

zephyr_library_sources(
        mbx_isr.c
        urpc.c
        urpc_client.c
        urpc_server.c
        urpc_mbox.c
        urpc_mbox_client.c
        urpc_mbox_server.c
        )

zephyr_library_include_directories(./)

# project(lsf_zephyr_urpc)

# add_library(${PROJECT_NAME} STATIC)

# file(GLOB SRCS ./*.c)
# target_sources(${PROJECT_NAME} PRIVATE ${SRCS})

# target_include_directories(${PROJECT_NAME} PUBLIC ./)

# # target_link_libraries(${PROJECT_NAME} PUBLIC urpc dbg)

