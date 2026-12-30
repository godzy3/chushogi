# Pass just the ephemeral loopback port down the pipe. The games communicate over TCP.
execute_process(
    COMMAND "${TEST_EXE}" --host
    COMMAND "${TEST_EXE}" --guest
    RESULTS_VARIABLE results
    TIMEOUT 15)
if(NOT results STREQUAL "0;0")
    message(FATAL_ERROR "LAN host and guest exited with ${results}")
endif()
