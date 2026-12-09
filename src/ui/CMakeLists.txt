# Qt desktop application
#
# ledger_gui_lib   every window, page and widget (a library so gui_tests can use it)
# DailySalesLedger the .exe: main.cpp + icon + the library

set(CMAKE_AUTOMOC ON)

configure_file(AppInfo.h.in ${CMAKE_CURRENT_BINARY_DIR}/generated/ui/AppInfo.h @ONLY)

add_library(ledger_gui_lib STATIC
    Theme.h Theme.cpp
    Format.h Format.cpp
    Icons.h Icons.cpp
    LedgerController.h LedgerController.cpp
    MainWindow.h MainWindow.cpp
    ScreenshotTool.h ScreenshotTool.cpp
    models/SalesTableModel.h models/SalesTableModel.cpp
    models/SalesFilterProxyModel.h models/SalesFilterProxyModel.cpp
    widgets/Card.h widgets/Card.cpp
    widgets/KpiCard.h widgets/KpiCard.cpp
    widgets/ChartFactory.h widgets/ChartFactory.cpp
    widgets/RankedList.h widgets/RankedList.cpp
    widgets/Toast.h widgets/Toast.cpp
    widgets/MethodPillDelegate.h widgets/MethodPillDelegate.cpp
    widgets/DateRangeBar.h widgets/DateRangeBar.cpp
    dialogs/TransactionDialog.h dialogs/TransactionDialog.cpp
    dialogs/ImportDialog.h dialogs/ImportDialog.cpp
    dialogs/FirstRunDialog.h dialogs/FirstRunDialog.cpp
    pages/DashboardPage.h pages/DashboardPage.cpp
    pages/TransactionsPage.h pages/TransactionsPage.cpp
    pages/ReportsPage.h pages/ReportsPage.cpp
    pages/SettingsPage.h pages/SettingsPage.cpp
    pages/AboutPage.h pages/AboutPage.cpp
)
target_include_directories(ledger_gui_lib PUBLIC
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(ledger_gui_lib PUBLIC ledger_backend Qt6::Widgets Qt6::Charts Qt6::Svg)

# Icons, the stylesheet and the sample data are built into the program
file(GLOB ICON_FILES ${CMAKE_SOURCE_DIR}/resources/icons/*.svg)
set(RESOURCE_FILES ${ICON_FILES} ${CMAKE_SOURCE_DIR}/resources/styles/dark.qss)
qt_add_resources(ledger_gui_lib "app_resources"
    PREFIX "/"
    BASE "${CMAKE_SOURCE_DIR}/resources"
    FILES ${RESOURCE_FILES})
set_source_files_properties(${CMAKE_SOURCE_DIR}/data/sample_sales.csv
    PROPERTIES QT_RESOURCE_ALIAS "data/sample_sales.csv")
qt_add_resources(ledger_gui_lib "sample_data"
    PREFIX "/"
    FILES ${CMAKE_SOURCE_DIR}/data/sample_sales.csv)

# The application
set(APP_SOURCES main.cpp)
if(WIN32)
    # .exe icon + version info (the icon path is filled in as an absolute path)
    set(APP_ICON_PATH "${CMAKE_SOURCE_DIR}/resources/app.ico")
    configure_file(${CMAKE_SOURCE_DIR}/resources/app.rc.in ${CMAKE_CURRENT_BINARY_DIR}/app.rc @ONLY)
    list(APPEND APP_SOURCES ${CMAKE_CURRENT_BINARY_DIR}/app.rc)
endif()
qt_add_executable(DailySalesLedger ${APP_SOURCES})
target_link_libraries(DailySalesLedger PRIVATE ledger_gui_lib)
set_target_properties(DailySalesLedger PROPERTIES
    WIN32_EXECUTABLE ON          # no console window behind the app on Windows
    OUTPUT_NAME "DailySalesLedger")

# ---------------------------------------------------------------
# Release packaging: "cmake --install" copies the .exe and, on Windows,
# runs windeployqt so the folder works on a PC without Qt installed.
# ---------------------------------------------------------------
install(TARGETS DailySalesLedger ledger_console
    RUNTIME DESTINATION .)
install(FILES
    ${CMAKE_SOURCE_DIR}/data/sample_sales.csv
    ${CMAKE_SOURCE_DIR}/LICENSE
    ${CMAKE_SOURCE_DIR}/THIRD_PARTY_NOTICES.md
    DESTINATION .)
if(WIN32)
    qt_generate_deploy_app_script(
        TARGET DailySalesLedger
        OUTPUT_SCRIPT deploy_script
        NO_TRANSLATIONS
        NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT ${deploy_script})
endif()
