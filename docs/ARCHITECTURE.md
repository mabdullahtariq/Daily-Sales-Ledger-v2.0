# Architecture guide

This document explains how the program is built: the layers, the important classes, how data
flows, and why each design decision was made. It is written so you can explain the project in a
technical interview.

---

## 1. The big picture

The original program was one 840-line file in which every function mixed three jobs: talking to
the user (`cin`/`cout`), applying business rules, and reading or writing `sales.csv`. Version 2
separates those jobs into **layers**. Each layer only uses the layers below it.

```
Presentation   src/ui (Qt desktop)        src/cli (console)
                      │                          │
Services       src/services  LedgerService, ReportExporter
                      │
Business logic src/core      Sale, Money, Validation, SalesLedger, ReportService
Storage        src/storage   CsvParser, SalesCsv, FileIO, AppSettings
```

* **core** knows nothing about files or screens. It can be tested on its own.
* **storage** knows how to read and write files, but not the business rules.
* **services** combine the two into actions such as "add a sale and save it safely".
* **presentation** only collects input and shows results. The desktop app and the console app
  are two different "faces" on exactly the same backend, which is why they always agree.

The backend (`core` + `storage` + `services`) is built as one static library, `ledger_backend`,
in plain C++17 without Qt. Only `src/ui` uses Qt.

## 2. Business logic: `src/core`

| Class / file | Responsibility | Key points to mention |
|---|---|---|
| `Sale` (struct) | One transaction: id, date, item, quantity, unit price, method | `totalCents()` is **calculated**, never stored, so it can never be wrong |
| `PaymentMethod` (enum class) | Cash, Card, Other | An enum makes an invalid method impossible to store; `parsePaymentMethod("CARD")` turns text into the enum |
| `Money` | `Cents` = `int64_t`; `parseCents("250.75")` → 25075; `formatPKR` | Floating-point numbers cannot store 0.10 exactly; whole numbers can, so totals never drift. More than 2 decimals is rejected |
| `Validation` | Every data rule: dates, IDs, quantities, prices, item names | One place for the rules. The console, the GUI form and the CSV importer all call these functions |
| `DateUtils` | Converting Excel dates, adding days/months | ISO dates (`2025-11-08`) sort correctly as plain text, so no date class is needed |
| `SalesLedger` (class) | Holds the records (`std::vector<Sale>`) and enforces unique IDs | **Encapsulation**: the vector is private; the only way in is `addSale`/`updateSale`/`removeSale`, which validate first |
| `ReportService` (namespace of functions) | Summary, period report, best sellers, payment breakdown, trends, date filtering | Functions only **read** a list of sales and return result structs (`SalesSummary`, `ItemTotal`...). They have no state, so they are easy to test |

**Parity with the original:** `bestSellingItems` uses `std::stable_sort` so tied items keep the
order they first appeared in, exactly like the original bubble sort. The tests check the numbers
against the original program's real output.

## 3. Storage: `src/storage`

| Class / file | Responsibility |
|---|---|
| `CsvParser` | A complete CSV reader/writer: quoted values, `""` inside quotes, BOM, `\r\n`, semicolon files, Windows-1252 conversion, line numbers for error messages |
| `SalesCsv` | The `sales.csv` format: heading row, column mapping by name, row checking with a reason per rejected row, writing with BOM + quotes |
| `FileIO` | Reading whole files and **atomic saving**: write `file.tmp` → rename `file` to `file.bak` → rename `file.tmp` to `file`. If any step fails, the original is put back |
| `AppSettings` | `settings.ini` in `%APPDATA%\DailySalesLedger`: the chosen data file and the first-run flag. Finds the real Documents folder with the Windows API (`SHGetKnownFolderPath`), which also works when Documents is moved to OneDrive |

Paths are UTF-8 strings and are converted to wide characters on Windows (`_wfopen`,
`std::filesystem::u8path`), so a user name with Urdu letters does not break saving.

## 4. Services: `src/services`

`LedgerService` is the **single entry point** both front ends use. Its golden rule is:
**memory and disk never disagree.**

```cpp
bool LedgerService::addSale(const Sale& sale, std::string& error)
{
    const SalesLedger previous = m_ledger;          // remember the current state
    if (!m_ledger.addSale(sale, error)) return false;  // business rules
    return saveOrUndo(previous, error);             // save, or go back to 'previous'
}
```

Other safety rules it enforces:

* every save keeps `sales.csv.bak`;
* if some rows of `sales.csv` cannot be loaded, a full copy of the file is made in `backups\`
  **before** the next save (otherwise those rows would be lost);
* if the file exists but cannot be read at all, `canSave()` becomes false and every change is
  refused, so an unreadable file is never overwritten by an empty ledger;
* imports happen in two steps, `prepareImport` (check, change nothing) and `commitImport`
  (add and save), and an existing Sales ID is never overwritten;
* exports never write over the live data file.

`ReportExporter` builds the report CSV (summary, revenue per day/month, payment methods, items).

## 5. Presentation

### Console: `src/cli`
`ConsoleApp` reproduces the original 13-option menu and wording. Each option reads input, calls a
`Validation` function or `LedgerService`, and prints the result. It contains no business rules.

### Desktop: `src/ui`

| Class | Role |
|---|---|
| `main.cpp` | Applies the theme, reads settings, opens the data file, shows the window, runs the first-run dialog |
| `LedgerController` (QObject) | The bridge between Qt and the backend. Converts `QString` ↔ `std::string`, calls `LedgerService`, and emits the **`dataChanged()` signal** after every change |
| `MainWindow` | Sidebar, header with the save-status indicator, `QStackedWidget` with the five pages, keyboard shortcuts |
| `DashboardPage`, `TransactionsPage`, `ReportsPage`, `SettingsPage`, `AboutPage` | One class per page. Each connects to `dataChanged()` and redraws itself from `ReportService` results |
| `SalesTableModel` + `SalesFilterProxyModel` | Qt's **model/view** pattern: the model holds the rows; the proxy filters (search, method, dates) and sorts by raw values (`SortRole`), so 9 sorts before 10 |
| `TransactionDialog`, `ImportDialog`, `FirstRunDialog` | Forms. The transaction form validates with the same `core/Validation` functions and stays open if saving fails |
| `ChartFactory` | Every Qt Charts call in one file (dark styling, rounded axis labels such as 100K) |
| `Card`, `KpiCard`, `RankedList`, `Toast`, `MethodPillDelegate`, `DateRangeBar` | Small reusable widgets that give the app a consistent look |
| `Theme` + `resources/styles/dark.qss` | Colours, fonts and the Qt Style Sheet (like CSS for Qt widgets) |

**Why signals and slots?** The pages do not know about each other. When the Transactions page
adds a sale, it does not have to tell the Dashboard. The controller emits `dataChanged()` and every
page that is connected updates itself. This is the **observer pattern**, built into Qt.

## 6. Data flows (step by step)

### Start-up
1. `AppSettings::load()` reads `settings.ini` (or uses `Documents\DailySalesLedger\sales.csv`).
2. `LedgerController::openConfiguredFile()` → `LedgerService::open()` → `SalesCsv::readFile()`.
3. Rows are checked; valid ones go into `SalesLedger`, invalid ones are listed in a `LoadReport`
   (and a safety copy of the file is made).
4. `MainWindow` is shown; problems are explained in a message; the welcome dialog runs once.

### Adding a sale in the GUI
1. `TransactionDialog::collect()` validates each field (`parseSalesId`, `validateDate`,
   `validateItemName`, `parseUnitPrice`).
2. `LedgerController::addSale()` → `LedgerService::addSale()` → `SalesLedger::addSale()` (duplicate
   check) → `SalesCsv::writeFile()` → `FileIO::writeFileAtomically()`.
3. If saving fails (file open in Excel), the change is undone and the dialog shows the message.
4. On success, `dataChanged()` is emitted and all pages refresh; a toast says "Transaction #N added".

### Importing a CSV from Excel
1. `ImportDialog` → `LedgerController::prepareImport()` → `LedgerService::prepareImport()`
   reads the file with the chosen date order and returns an `ImportPlan` (new rows, duplicate IDs,
   invalid rows with line numbers). **Nothing is changed yet.**
2. The user reviews the preview and clicks **Import N records**.
3. `commitImport()` adds the rows and saves once; if saving fails the ledger is restored.

## 7. Design decisions you can defend

| Decision | Reason |
|---|---|
| Integer cents instead of `double` | Exact money arithmetic; no "0.30000000000000004" problems in totals |
| CSV instead of a database | Required compatibility with the existing `sales.csv` and with Excel; simple for a small business |
| Atomic save + `.bak` | A crash or power cut during saving can never leave a half-written file |
| Undo on failed save | The original program said "make the change again", which then failed with "ID already exists" |
| Backend without Qt | Testable without a GUI; reused by the console app; independent of the UI framework |
| `enum class PaymentMethod` | The compiler prevents invalid payment methods |
| `std::vector` instead of a fixed array | No 500-record limit; memory grows as needed |
| `ChartFactory` | Qt Charts is deprecated from Qt 6.10; moving to Qt Graphs later only changes one file |
| Fusion style + stylesheet | The same modern look on every Windows version |

## 8. OOP principles in this project

* **Encapsulation:** `SalesLedger` hides its vector; `LedgerService` hides the file path and the
  save/undo logic.
* **Single responsibility:** each class has one job (parse CSV, validate, compute reports, draw a
  chart...).
* **Abstraction:** pages call `controller->addSale(sale, error)` without knowing about files.
* **Reuse:** both front ends share one backend; widgets such as `Card` and `KpiCard` are reused on
  every page.
* **Inheritance (from Qt):** pages derive from `QWidget`, models from `QAbstractTableModel` /
  `QSortFilterProxyModel`, and the pill painter from `QStyledItemDelegate`, overriding virtual
  functions such as `data()`, `filterAcceptsRow()` and `paint()`.

## 9. Questions you may be asked

**Why not store the total in the file?** It is written for Excel users, but ignored when reading
and always recalculated, so a wrong value in the file can never cause a wrong report.

**What happens if Excel has the file open?** Windows locks the file. The save fails, the change is
undone, the status turns amber ("Last save failed") and the message tells the user to close Excel.

**How do you know the new reports are correct?** The test `core_tests` uses a dataset whose
results were taken from the original program's real output, and `legacy_compatibility` runs both
programs on each other's files and compares totals.

**How would you scale this?** Replace `SalesCsv` with a SQLite storage class behind the same
`LedgerService` interface. The pages and the console app would not change.

**What is the model/view pattern?** The model (`SalesTableModel`) owns the data; the view
(`QTableView`) only draws it; a proxy model in between filters and sorts without copying the data.
