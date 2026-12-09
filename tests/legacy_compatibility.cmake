# Proves that the new program and the ORIGINAL program can read each other's files.
#
#   1. The new console app opens a file written in the original format
#      and its summary shows the same totals as the original program.
#   2. The new console app exports the records (new writer: BOM, quotes, CRLF).
#   3. The ORIGINAL program loads that exported file and prints the same totals.

file(REMOVE_RECURSE "${WORK_DIR}")
file(MAKE_DIRECTORY "${WORK_DIR}/new" "${WORK_DIR}/legacy")
file(COPY "${PARITY_FILE}" DESTINATION "${WORK_DIR}/new")

# Step 1 + 2: new app reads the original-format file, shows the summary, exports
file(WRITE "${WORK_DIR}/new_input.txt" "8\n7\nexported.csv\n13\n")
execute_process(
    COMMAND "${NEW_CONSOLE}" --file parity_sales.csv
    WORKING_DIRECTORY "${WORK_DIR}/new"
    INPUT_FILE "${WORK_DIR}/new_input.txt"
    OUTPUT_VARIABLE new_output
    RESULT_VARIABLE new_result)
if(NOT new_result EQUAL 0)
    message(FATAL_ERROR "New console app failed:\n${new_output}")
endif()
if(NOT new_output MATCHES "Loaded 10 record")
    message(FATAL_ERROR "New app did not load the original-format file:\n${new_output}")
endif()
if(NOT new_output MATCHES "Total revenue: +PKR 8,569\\.98")
    message(FATAL_ERROR "New app summary differs from the original program:\n${new_output}")
endif()
if(NOT new_output MATCHES "Average transaction value: +PKR 857\\.00")
    message(FATAL_ERROR "New app average differs from the original program:\n${new_output}")
endif()
if(NOT EXISTS "${WORK_DIR}/new/exported.csv")
    message(FATAL_ERROR "New app did not export:\n${new_output}")
endif()

# Step 3: the original program reads the file written by the new program
file(COPY_FILE "${WORK_DIR}/new/exported.csv" "${WORK_DIR}/legacy/sales.csv")
file(WRITE "${WORK_DIR}/legacy_input.txt" "8\n12\n13\n")
execute_process(
    COMMAND "${LEGACY_CONSOLE}"
    WORKING_DIRECTORY "${WORK_DIR}/legacy"
    INPUT_FILE "${WORK_DIR}/legacy_input.txt"
    OUTPUT_VARIABLE legacy_output
    RESULT_VARIABLE legacy_result)
if(NOT legacy_result EQUAL 0)
    message(FATAL_ERROR "Original program failed:\n${legacy_output}")
endif()
if(NOT legacy_output MATCHES "Loaded 10 record")
    message(FATAL_ERROR "Original program could not load the new file:\n${legacy_output}")
endif()
if(legacy_output MATCHES "had invalid data")
    message(FATAL_ERROR "Original program rejected rows of the new file:\n${legacy_output}")
endif()
if(NOT legacy_output MATCHES "Total revenue: +8569\\.98")
    message(FATAL_ERROR "Original program shows different totals:\n${legacy_output}")
endif()
if(NOT legacy_output MATCHES "Card +4 +4649\\.98 +54\\.26")
    message(FATAL_ERROR "Original program payment analysis differs:\n${legacy_output}")
endif()

message(STATUS "Original <-> new file compatibility: OK (10 records, PKR 8,569.98 in both programs)")
