foreach(case IN ITEMS Nested Relations While Random Missing)
    add_test(NAME parser.coursework.cli.${case} COMMAND ${CMAKE_COMMAND}
        -DCLI=$<TARGET_FILE:parser_cli> -DLAB=coursework -DCASE=${case}
        -P "${CMAKE_CURRENT_SOURCE_DIR}/../run.cmake")
endforeach()
add_test(NAME parser.coursework.syntax COMMAND ${CMAKE_COMMAND}
    -DCLI=$<TARGET_FILE:parser_cli> -P "${CMAKE_CURRENT_SOURCE_DIR}/syntax.cmake")
add_executable(parser_contract_tests contract.cpp)
target_link_libraries(parser_contract_tests PRIVATE pascal_parser)
add_test(NAME parser.coursework.contract COMMAND parser_contract_tests)
