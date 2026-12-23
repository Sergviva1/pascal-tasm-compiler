execute_process(COMMAND "${CLI}" "${CMAKE_CURRENT_LIST_DIR}/T${N}.pas"
    RESULT_VARIABLE rc OUTPUT_VARIABLE tokens ERROR_VARIABLE diagnostic)

if(N MATCHES "^(3|4|7|8|9)$")
    set(expected_rc 2)
else()
    set(expected_rc 0)
endif()
if(NOT rc STREQUAL "${expected_rc}" OR NOT tokens MATCHES "EOF")
    message(FATAL_ERROR "T${N}: ${rc} вместо ${expected_rc}\n${diagnostic}\n${tokens}")
endif()
