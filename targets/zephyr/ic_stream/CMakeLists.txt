# SPDX-License-Identifier: Apache-2.0

zephyr_library_sources(
        # ic_fence.c
        # ic_proxy.c
        ic_stream_consumer.c
        )

zephyr_library_include_directories(./fifo)