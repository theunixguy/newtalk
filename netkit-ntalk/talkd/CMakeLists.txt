# NewTalk modifications: 2026-12-17
# Make TCP Wrappers support an optional build dependency.


include_directories(BEFORE "../include/")

add_executable(
    in.ntalkd
    talkd.c
    announce.c
    process.c
    table.c
    print.c
    repairs.c
)
option(NEWTALK_USE_TCP_WRAPPERS
    "Build with TCP Wrappers support" ON)

if(NEWTALK_USE_TCP_WRAPPERS)
    find_path(TCP_WRAPPERS_INCLUDE_DIR tcpd.h)
    find_library(TCP_WRAPPERS_LIBRARY wrap)

    if(NOT TCP_WRAPPERS_INCLUDE_DIR OR NOT TCP_WRAPPERS_LIBRARY)
        message(FATAL_ERROR
            "TCP Wrappers unavailable. Configure with "
            "-DNEWTALK_USE_TCP_WRAPPERS=OFF to build without it.")
    endif()

    target_include_directories(in.ntalkd PRIVATE
        ${TCP_WRAPPERS_INCLUDE_DIR})
    target_compile_definitions(in.ntalkd PRIVATE
        HAVE_TCP_WRAPPERS=1)
    target_link_libraries(in.ntalkd
        ${TCP_WRAPPERS_LIBRARY})

    message(STATUS "TCP Wrappers support enabled")
else()
    message(STATUS "TCP Wrappers support disabled")
endif()
install(
    TARGETS in.ntalkd
    DESTINATION ${SBIN_DIR}
)
install(
    CODE "execute_process( \
        COMMAND ${CMAKE_COMMAND} -E create_symlink \
        in.ntalkd \$ENV{DESTDIR}${SBIN_DIR}/in.talkd \
    )"
)

install(
    FILES talkd.8
    DESTINATION ${MAN_DIR}/man8/
    RENAME in.ntalkd.8
)
install(
    CODE "execute_process( \
        COMMAND ${CMAKE_COMMAND} -E create_symlink \
        in.ntalkd.8 \$ENV{DESTDIR}${MAN_DIR}/man8/in.talkd.8 \
    )"
)
install(
    CODE "execute_process( \
        COMMAND ${CMAKE_COMMAND} -E create_symlink \
        in.ntalkd.8 \$ENV{DESTDIR}${MAN_DIR}/man8/ntalkd.8 \
    )"
)
install(
    CODE "execute_process( \
        COMMAND ${CMAKE_COMMAND} -E create_symlink \
        in.ntalkd.8 \$ENV{DESTDIR}${MAN_DIR}/man8/talkd.8 \
    )"
)
