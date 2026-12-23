add_library(pascal_codegen_lab4 generator.cpp ast_loader.cpp)
target_include_directories(pascal_codegen_lab4 PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${PROJECT_SOURCE_DIR}/parser")
target_link_libraries(pascal_codegen_lab4 PUBLIC pascal_contracts)
add_executable(codegen_lab4 main.cpp)
target_link_libraries(codegen_lab4 PRIVATE pascal_codegen_lab4)

if(BUILD_TESTING)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/tests"
                        "${CMAKE_CURRENT_BINARY_DIR}/results"
                        "${CMAKE_CURRENT_BINARY_DIR}/TASM")
    foreach(test t1 t2 t3 t4)
        configure_file("tests/${test}.ast" "tests/${test}.ast" COPYONLY)
    endforeach()
    add_test(NAME codegen.lab4 COMMAND codegen_lab4)
    set_tests_properties(codegen.lab4 PROPERTIES WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
endif()
