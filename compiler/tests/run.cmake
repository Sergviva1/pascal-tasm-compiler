file(MAKE_DIRECTORY "${OUTPUT_DIR}")

if(CASE STREQUAL "SameFile")
    set(source "${OUTPUT_DIR}/SameFile.pas")
    configure_file("${FIXTURES}/Hex.pas" "${source}" COPYONLY)
    file(SHA256 "${source}" before)
    execute_process(COMMAND "${COMPILER}" "${source}" -o "${source}"
        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)
    file(SHA256 "${source}" after)
    if(NOT status STREQUAL "1" OR NOT before STREQUAL after OR
       NOT output STREQUAL "" OR NOT error MATCHES "Входной и выходной файлы совпадают")
        message(FATAL_ERROR "${CASE}: код ${status}\n${output}${error}")
    endif()
    return()
endif()

set(asm "${OUTPUT_DIR}/${CASE}.asm")
file(REMOVE "${asm}")
execute_process(COMMAND "${COMPILER}" "${FIXTURES}/${CASE}.pas" -o "${asm}"
    RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE error)

if(CASE MATCHES "^(T3|T4)$")
    file(READ "${FIXTURES}/expected/${CASE}.txt" expected)
    if(NOT status STREQUAL "3" OR EXISTS "${asm}" OR
       NOT output STREQUAL "" OR NOT error STREQUAL expected)
        message(FATAL_ERROR "${CASE}: ожидалась ошибка без ASM, код ${status}\n${output}${error}")
    endif()
else()
    if(NOT status STREQUAL "0" OR NOT EXISTS "${asm}" OR
       NOT output STREQUAL "" OR NOT error STREQUAL "")
        message(FATAL_ERROR "${CASE}: ожидался ASM, код ${status}\n${output}${error}")
    endif()
    file(READ "${asm}" text)
    if(NOT text MATCHES "[.]8086" OR NOT text MATCHES "END main")
        message(FATAL_ERROR "${CASE}: нет начала или конца модуля ASM")
    endif()
    if(CASE STREQUAL "T2" AND (NOT text MATCHES "call p_4" OR
                              NOT text MATCHES "mov word ptr es:\\[bx\\], ax"))
        message(FATAL_ERROR "${CASE}: нет вызова вложенной процедуры или записи через указатель")
    elseif(CASE STREQUAL "Hex" AND NOT text MATCHES "mov ax, 255")
        message(FATAL_ERROR "${CASE}: нет значения 255 в ASM")
    endif()
endif()
