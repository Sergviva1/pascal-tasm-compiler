add_executable(pascalc main.cpp)
target_link_libraries(pascalc PRIVATE pascal_source_file pascal_codegen_lab4)

if(BUILD_TESTING)
    foreach(case IN ITEMS T2 Hex T3 T4 SameFile)
        add_test(NAME compiler.${case} COMMAND ${CMAKE_COMMAND}
            -DCOMPILER=$<TARGET_FILE:pascalc> -DCASE=${case}
            "-DFIXTURES=${PROJECT_SOURCE_DIR}/parser/tests/lab4"
            "-DOUTPUT_DIR=${CMAKE_CURRENT_BINARY_DIR}/test-output"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/run.cmake")
    endforeach()
endif()
