# Daily Sales Ledger - build file
#
# Targets:
#   ledger_backend    business logic + storage + services (plain C++17, no Qt)
#   DailySalesLedger  the Qt 6 desktop application          (needs Qt 6)
#   ledger_console    the console application (same backend as the desktop app)
#   legacy_console    the ORIGINAL single-file program, unchanged
#   core_tests, storage_tests, service_tests, gui_tests   automatic tests (run: ctest)
#
# If Qt 6 is not found, everything except the desktop app and gui_tests
# is still built, so the backend can be developed and tested without Qt.

cmake_minimum_required(VERSION 3.21)

project(DailySalesLedger
    VERSION 2.0.0
    DESCRIPTION "Daily Sales Ledger and Business Reporting System"
    HOMEPAGE_URL "https://github.com/"
    LANGUAGES CXX)

# Shown on the About page. Change these to your own details.
set(APP_DEVELOPER "Muhammad Abdullah Tariq" CACHE STRING "Developer name shown on the About page")
set(APP_ACADEMIC_INFO "FAST NUCES Karachi - BS Business Analytics" CACHE STRING "Academic information shown on the About page")

option(BUILD_GUI "Build the Qt desktop application" ON)
option(BUILD_TESTS "Build the automatic tests" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8 /permissive-)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# With MinGW, link the C++ runtime into the programs so they run without
# extra DLLs (libstdc++-6.dll, libgcc_s_seh-1.dll).
if(MINGW)
    add_link_options(-static-libgcc -static-libstdc++)
endif()

# ---------------------------------------------------------------
# Backend library: used by BOTH the console app and the desktop app
# ---------------------------------------------------------------
add_library(ledger_backend STATIC
    # core: business rules, no file or screen I/O
    src/core/StringUtils.cpp
    src/core/PaymentMethod.cpp
    src/core/Money.cpp
    src/core/DateUtils.cpp
    src/core/Validation.cpp
    src/core/SalesLedger.cpp
    src/core/ReportService.cpp
    # storage: files and settings
    src/storage/FileIO.cpp
    src/storage/CsvParser.cpp
    src/storage/SalesCsv.cpp
    src/storage/AppSettings.cpp
    # services: what the front ends call
    src/services/LedgerService.cpp
    src/services/ReportExporter.cpp
)
target_include_directories(ledger_backend PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(WIN32)
    # SHGetKnownFolderPath (find the Documents and AppData folders)
    target_link_libraries(ledger_backend PUBLIC shell32 ole32 uuid)
endif()

# ---------------------------------------------------------------
# Console application (new, uses the shared backend)
# ---------------------------------------------------------------
add_executable(ledger_console
    src/cli/ConsoleApp.cpp
    src/cli/console_main.cpp
)
target_link_libraries(ledger_console PRIVATE ledger_backend)

# ---------------------------------------------------------------
# The original program, kept exactly as it was (backup + reference)
# ---------------------------------------------------------------
add_executable(legacy_console legacy/DailySalesLedger.cpp)

# ---------------------------------------------------------------
# Qt desktop application
# ---------------------------------------------------------------
if(BUILD_GUI)
    find_package(Qt6 6.4 COMPONENTS Widgets Charts Svg)
    if(Qt6_FOUND)
        add_subdirectory(src/ui)
    else()
        message(WARNING
            "Qt 6 (Widgets, Charts, Svg) was not found, so the desktop app will not be built.\n"
            "Install Qt 6 and pass its folder, for example:\n"
            "  cmake -S . -B build -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/mingw_64\n"
            "See docs/WINDOWS_SETUP.md.")
    endif()
endif()

# ---------------------------------------------------------------
# Tests
# ---------------------------------------------------------------
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
