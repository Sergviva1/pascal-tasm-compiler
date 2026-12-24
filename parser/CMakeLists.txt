add_library(pascal_parser parser.cpp)
target_include_directories(pascal_parser PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(pascal_parser PUBLIC pascal_contracts)

add_library(pascal_source_file source_file.cpp)
target_link_libraries(pascal_source_file PUBLIC pascal_parser PRIVATE pascal_lexer)

add_executable(parser_cli main.cpp)
target_link_libraries(parser_cli PRIVATE pascal_source_file)

if(BUILD_TESTING)
    add_subdirectory(tests/coursework)
    foreach(lab IN ITEMS lab1 lab2 lab3 lab4)
        set(runner parser_${lab}_tests)
        add_executable(${runner} tests/${lab}/tests.cpp)
        target_link_libraries(${runner} PRIVATE pascal_parser)
        foreach(n RANGE 1 4)
            add_test(NAME parser.${lab}.T${n} COMMAND ${CMAKE_COMMAND}
                -DRUNNER=$<TARGET_FILE:${runner}> -DLAB=${lab} -DCASE=T${n}
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/run.cmake")
            add_test(NAME parser.${lab}.cli.T${n} COMMAND ${CMAKE_COMMAND}
                -DCLI=$<TARGET_FILE:parser_cli> -DLAB=${lab} -DCASE=T${n}
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/run.cmake")
        endforeach()
    endforeach()
    foreach(case IN ITEMS Hex Comments)
        add_test(NAME parser.lab4.cli.${case} COMMAND ${CMAKE_COMMAND}
            -DCLI=$<TARGET_FILE:parser_cli> -DLAB=lab4 -DCASE=${case}
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/run.cmake")
    endforeach()
    add_test(NAME parser.lab1.boundaries COMMAND parser_lab1_tests --boundaries)
    add_test(NAME parser.lab2.extra COMMAND parser_lab2_tests --extra)
    add_test(NAME parser.lab3.extra COMMAND parser_lab3_tests --extra)
    add_test(NAME parser.lab4.extra COMMAND parser_lab4_tests --extra)
endif()
