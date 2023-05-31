zephyr_library()

zephyr_include_directories(../include)

zephyr_library_sources(csk_os_memory.c)
zephyr_library_sources(csk_os_queue.c)
zephyr_library_sources(csk_os_semaphore.c)
zephyr_library_sources(csk_os_thread.c)
zephyr_library_sources(csk_os_timer.c)
