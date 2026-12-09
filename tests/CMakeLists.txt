# Automatic tests. Run them all with:   ctest --test-dir build --output-on-failure

set(TEST_DATA_DIR "${CMAKE_CURRENT_SOURCE_DIR}")

foreach(test_name core_tests storage_tests service_tests)
    add_executable(${test_name} ${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE ledger_backend)
    target_compile_definitions(${test_name} PRIVATE TEST_DATA_DIR="${TEST_DATA_DIR}")
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

# End-to-end check in both directions between the NEW console app and the
# ORIGINAL program (see legacy_compatibility.cmake).
add_test(NAME legacy_compatibility
    COMMAND ${CMAKE_COMMAND}
        -DNEW_CONSOLE=$<TARGET_FILE:ledger_console>
        -DLEGACY_CONSOLE=$<TARGET_FILE:legacy_console>
        -DPARITY_FILE=${TEST_DATA_DIR}/parity_sales.csv
        -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/legacy_compat
        -P ${CMAKE_CURRENT_SOURCE_DIR}/legacy_compatibility.cmake)

# Desktop app tests (only when Qt was found)
if(TARGET ledger_gui_lib)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    set(CMAKE_AUTOMOC ON)
    add_executable(gui_tests gui_tests.cpp)
    target_link_libraries(gui_tests PRIVATE ledger_gui_lib Qt6::Test)
    target_compile_definitions(gui_tests PRIVATE TEST_DATA_DIR="${TEST_DATA_DIR}")
    add_test(NAME gui_tests COMMAND gui_tests -platform offscreen)
    if(WIN32)
        # Let the test find the Qt DLLs (C:/Qt/<version>/mingw_64/bin) without copying them
        get_filename_component(QT_BIN_DIR "${Qt6_DIR}/../../../bin" ABSOLUTE)
        set_tests_properties(gui_tests PROPERTIES ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${QT_BIN_DIR}")
    endif()
endif()
