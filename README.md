<div align="center">

<img src="resources/icons/logo.svg" width="84" alt="Daily Sales Ledger logo">

# Daily Sales Ledger & Business Reporting System

**A C++ / Qt 6 desktop application that turns daily sales records into business insight.**

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/Qt-6%20Widgets%20%2B%20Charts-41CD52?logo=qt&logoColor=white)
![CMake](https://img.shields.io/badge/build-CMake-064F8C?logo=cmake&logoColor=white)
![Platform](https://img.shields.io/badge/platform-Windows%2011-0078D6?logo=windows&logoColor=white)
![Verification](https://img.shields.io/badge/verification-Windows%2011%20checked-34D399)
![License: MIT](https://img.shields.io/badge/license-MIT-A78BFA)

<img src="docs/screenshots/01-dashboard.png" alt="Dashboard" width="900">

</div>

---

## Contents

- [Overview](#overview)
- [Problem statement](#problem-statement)
- [Features](#features)
- [Screenshots](#screenshots)
- [Technologies](#technologies)
- [Architecture](#architecture)
- [Installation](#installation)
- [Building](#building)
- [Usage](#usage)
- [Testing](#testing)
- [Project structure](#project-structure)
- [Known limitations](#known-limitations)
- [Future improvements](#future-improvements)
- [Licence](#licence)

## Overview

Daily Sales Ledger started as a menu-driven Python console program for recording sales. Version 2
re-engineered in C++ with a Qt 6 desktop interface:

- a **shared C++ backend** (business rules, reporting, CSV storage) with no user-interface code,
- a **Qt 6 desktop app** with a dark dashboard, transaction management, reports and charts,
- a **console app** that offers the original 13-option menu on top of the same backend.

Both front ends call the same `LedgerService`, so validation rules and every reported figure are
identical. The original program is kept unchanged in [`legacy/`](legacy/) and an automated test
proves that the old and new programs read each other's `sales.csv` files and report the same totals.

## Problem statement

Small shops, cafés and market stalls often record sales in a notebook or a loose spreadsheet.
That makes it hard to answer simple business questions:

- *How much did we sell today, this month, this year?*
- *Which products sell the most units, and which bring in the most money?*
- *How do customers pay: cash, card or mobile wallets?*
- *Is revenue going up or down?*

Daily Sales Ledger records each sale once, keeps the data in a CSV file that opens in Excel, and
answers those questions instantly with KPI cards, charts and exportable reports, while protecting
the data against typos, duplicate IDs, Excel quirks and accidental loss.

## Features

### Transaction management
- Add, view, search, update and delete sales (confirmation before deleting, multi-select delete).
- Search by item name or Sales ID; filter by payment method and date range; sort by any column.
- Form validation with clear messages: real calendar dates, unique Sales IDs, quantities 1-999,999,
  prices with at most 2 decimals; the total is calculated live.
- Item auto-complete from items sold before.

### Business reporting
- Total revenue, transactions, units sold, average transaction value, highest-value transaction.
- Daily and monthly sales reports for any date range (presets: today, last 7/30/90 days, this
  month, last month, this year, custom).
- Revenue trend chart (gaps shown as zero), payment-method comparison, best-selling products by
  **quantity** and by **revenue**, and a quantity-versus-revenue table with revenue share and
  average price.
- Export any report or any filtered transaction list to CSV for Excel.

### Data safety
- **Money is stored as whole paisa** (integer cents), so totals are always exact.
- **Atomic-save strategy:** every save writes a temporary file and then replaces the original; the
  previous version is kept as `sales.csv.bak`.
- **The service attempts to undo in-memory changes when a save reports failure.** Windows failure-path
  tests are not fully passing yet; see the verification report before relying on this as a guarantee.
- Imports show a **preview** first, list every rejected row with its **line number and reason**,
  and **never overwrite** an existing Sales ID.
- If some rows of `sales.csv` cannot be read, a **full copy of the original file** is kept before
  anything is saved. If the file cannot be read at all, the app becomes read-only instead of
  overwriting it.
- Dated backups, restore from backup, and "delete all" (which makes a backup first).

### Excel and CSV compatibility
- Reads the original `sales.csv` format unchanged; files written by v2 can still be read by the
  original program (tested automatically).
- Handles quoted values (`"Rice, 5kg"`), quotes inside values, UTF-8 (Urdu, accents), the Excel
  UTF-8 BOM, Windows line endings, semicolon-separated files, old Windows-1252 files, prices such as
  `1,250.00` or `PKR 80`, rearranged columns, and Excel's regional dates (`08/11/2025`, with an option).

### Desktop experience
- Dark SaaS-style interface: sidebar navigation, KPI cards, rounded cards, styled tables, coloured
  payment pills, charts, toast notifications, empty states, tooltips and keyboard shortcuts.
- First-launch welcome: finds an existing `sales.csv` from the original program and offers to
  import it, or loads a 1,159-transaction sample dataset.
- Configurable data location (default `Documents\DailySalesLedger\sales.csv`), shared with the
  console app.

## Screenshots

> All screenshots are of the real application, rendered from the sample dataset by the app's
> built-in `--screenshots` option.

| Transactions | Reports |
|---|---|
| <img src="docs/screenshots/02-transactions.png" alt="Transactions page"> | <img src="docs/screenshots/03-reports.png" alt="Reports page"> |

| Settings | Add transaction |
|---|---|
| <img src="docs/screenshots/04-settings.png" alt="Settings page"> | <img src="docs/screenshots/05-add-transaction.png" alt="Add transaction form"> |

| CSV import check | First launch |
|---|---|
| <img src="docs/screenshots/06-import-check.png" alt="Import preview with rejected rows"> | <img src="docs/screenshots/07-first-run.png" alt="Welcome dialog"> |

<details>
<summary>More: empty state and About page</summary>

<img src="docs/screenshots/08-empty-dashboard.png" alt="Empty dashboard" width="800">
<img src="docs/screenshots/09-about.png" alt="About page" width="800">
</details>

## Technologies

| Area | Technology |
|---|---|
| Language | C++17 (business logic, storage and GUI) |
| Desktop interface | Qt 6 Widgets, styled with a Qt Style Sheet (`resources/styles/dark.qss`) |
| Charts | Qt Charts (all chart code in one file, `ChartFactory`) |
| Build system | CMake 3.21+ with presets, Ninja |
| Compiler | MinGW-w64 (GCC 13) shipped with Qt (MSVC 2022 is supported by the build files but untested) |
| Data storage | CSV (UTF-8), Excel-compatible |
| Testing | Plain C++ test programs + Qt Test, run with CTest |
| Packaging | `windeployqt` via `cmake --install` |

No Python, JavaScript or web technologies are used.

## Architecture

```
┌─────────────────────────── Presentation ───────────────────────────┐
│  Qt desktop app (src/ui)                 Console app (src/cli)      │
│  MainWindow, pages, dialogs, charts      ConsoleApp: 13-option menu │
│            │  LedgerController (Qt signals)        │                │
└────────────┼───────────────────────────────────────┼────────────────┘
             ▼                                       ▼
┌──────────────────────────── Services ──────────────────────────────┐
│  LedgerService: change → save → undo on failure; import/export;     │
│                 backups; data-file location                         │
│  ReportExporter: report CSV                                         │
└────────────┬───────────────────────────────────────┬────────────────┘
             ▼                                       ▼
┌──────── Business logic (src/core) ────────┐ ┌──── Storage (src/storage) ────┐
│ Sale, PaymentMethod, Money (cents)         │ │ CsvParser (RFC 4180)          │
│ Validation, DateUtils                      │ │ SalesCsv (sales.csv format)   │
│ SalesLedger (records + rules)              │ │ FileIO (atomic save, .bak)    │
│ ReportService (KPIs, trends, rankings)     │ │ AppSettings (settings.ini)    │
└────────────────────────────────────────────┘ └───────────────────────────────┘
```

**Data flow for "add a sale" in the desktop app:**
`TransactionDialog` checks each field with `core/Validation` → `LedgerController::addSale` →
`LedgerService::addSale` adds it to `SalesLedger` and writes `sales.csv` through `SalesCsv` /
`FileIO` → if saving fails the change is undone and the error is shown in the form → on success the
controller emits `dataChanged()` → Dashboard, Transactions, Reports and Settings redraw from the
new data.

A detailed walkthrough of every class, written for interviews, is in
[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md).

## Installation

### Option A: run the release package (no Qt needed)

1. Download `DailySalesLedger-Windows-v2.0.0.zip` from the GitHub **Releases** page (or use the matching asset name on your release).
2. Unzip it anywhere and double-click **`DailySalesLedger.exe`**.

### Option B: build from source

Full step-by-step instructions for Windows 11 (Qt, MinGW, CMake, Ninja, VS Code) are in
**[`docs/WINDOWS_SETUP.md`](docs/WINDOWS_SETUP.md)**. In short:

1. Install Qt 6 (6.8 or newer) with the Qt Online Installer. Select **MinGW 64-bit**,
   **Qt Charts**, **Qt SVG**, and the **MinGW**, **CMake** and **Ninja** build tools.
2. Set the user environment variable `QT_DIR` to the Qt kit folder, e.g. `C:\Qt\6.12.1\mingw_64` (the verified build used Qt 6.12.1).
3. Add these folders to your user `PATH`: `%QT_DIR%\bin`, `C:\Qt\Tools\mingw1510_64\bin`,
   `C:\Qt\Tools\CMake_64\bin`, `C:\Qt\Tools\Ninja`.
4. Install the VS Code extensions **C/C++** and **CMake Tools**.

## Building

From the VS Code terminal (PowerShell) in the project folder:

```powershell
# Development build (verified with Qt 6.12.1 + MinGW 15.1.0)
cmake --preset debug -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw1510_64/bin/g++.exe"
cmake --build --preset debug
ctest --preset debug

# Run
.\build\debug\src\ui\DailySalesLedger.exe       # desktop app
.\build\debug\ledger_console.exe                 # console app (same data file)
.\build\debug\legacy_console.exe                 # the original program, unchanged
```

In VS Code you can also pick the **Debug** preset in the CMake Tools status bar, then click
**Build** and **Run**.

### Release package

The one-command script `scripts\build-release.ps1` stops when any test fails. On the verified
Windows 11 setup, Debug and Release builds succeeded but `storage_tests` and `service_tests`
currently have unresolved permission/failure-path test failures (see
[`docs/VERIFICATION_REPORT.md`](docs/VERIFICATION_REPORT.md)). Do not treat the script as a
verified Windows release path until those tests are resolved.

The standalone app was deployed manually with `windeployqt` and launched successfully on the
same Windows 11 PC after Qt and MinGW were removed from the active `PATH`. The release archive
should include `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `licenses/` alongside the executable.

| What | Where | Contains |
|---|---|---|
| **Source code** | the repository | `src/`, `tests/`, `CMakeLists.txt`, docs; no binaries |
| **Development build** | `build\debug\` | debug `.exe` files that need Qt on `PATH` |
| **Distributable app** | `dist\DailySalesLedger-<version>-win64\` and `.zip` | release `.exe` + Qt DLLs + plugins + licences; runs on any 64-bit Windows 10/11 PC |

## Usage

1. **First launch:** choose to start empty, import your existing `sales.csv` (the app looks for
   one next to the program, in Documents, Desktop and Downloads), or load the sample data.
2. **Dashboard:** pick a period at the top right; switch the revenue chart between Daily and
   Monthly; switch best sellers between Quantity and Revenue.
3. **Transactions:** type in the search box, choose a payment method or date range, click a column
   header to sort. **Add transaction** (Ctrl+N), double-click a row to edit, press **Delete** to
   delete (with confirmation). **Export view** saves the rows you see.
4. **Reports:** choose a period and *Group by* Day or Month. **Export report** saves the summary,
   trend, payment and item sections as one CSV; **Export transactions** saves the raw records.
5. **Settings:** see where the data lives, move it, import or export CSV, make or restore backups.

**Importing from Excel:** in Excel use *File → Save As → CSV UTF-8*. If your dates look like
`08/11/2025`, choose the matching date format in the import dialog.

**Keyboard shortcuts:** Ctrl+1 to Ctrl+5 switch pages · Ctrl+N new · Ctrl+F search · Enter edit ·
Delete delete · F5 reload · Ctrl+I import · Ctrl+E export.

**Console app:** `ledger_console` uses the same data file as the desktop app (or
`ledger_console --file other.csv`). Its menu is identical to the original program's.

## Testing

```powershell
ctest --preset debug          # all suites
.\build\debug\tests\core_tests.exe   # or one suite, with details
```

| Suite | What it checks |
|---|---|
| `core_tests` | validation, money in cents, ledger add/update/delete/search, duplicate IDs, every report; figures cross-checked against the **original program's output** |
| `storage_tests` | CSV parsing (quotes, BOM, semicolons, encodings, line numbers), original-format compatibility, export/import round trip, atomic saving and `.bak`, missing/locked/read-only files, settings, report export |
| `service_tests` | persistence across restarts, failed saves undone, damaged files protected, import preview/commit, export, backup, restore, delete-all, relocate, 5,000 records |
| `legacy_compatibility` | runs the **new console app and the original program** on each other's files and compares totals |
| `gui_tests` | (headless) dashboard KPI values, live updates after add/edit/delete, transaction filters and sorting, reports page, restart, navigation |

The test areas requested for this project (adding, updating, deleting, searching, duplicates,
invalid dates/quantities/prices, empty data, revenue, average, daily, monthly, payment analysis,
best sellers, CSV import, export, round trip, original-file compatibility, persistence, missing
files, malformed rows, permission/locked-file errors) have corresponding automated coverage, but not every suite currently passes on Windows. Linux
reported 5/5 suites passing in the original verification run; the current Windows result is 3/5
suites passing. See [`docs/VERIFICATION_REPORT.md`](docs/VERIFICATION_REPORT.md) for the exact
environments and results.

## Project structure

```
DailySalesLedger/
├── CMakeLists.txt            build: backend library, console app, legacy app, tests, GUI
├── CMakePresets.json         debug / release presets for VS Code and the terminal
├── src/
│   ├── core/                 business logic (no I/O): Sale, Money, Validation, SalesLedger, ReportService
│   ├── storage/              CsvParser, SalesCsv, FileIO, AppSettings
│   ├── services/             LedgerService (used by both front ends), ReportExporter
│   ├── cli/                  new console front end
│   └── ui/                   Qt desktop app
│       ├── pages/            Dashboard, Transactions, Reports, Settings, About
│       ├── dialogs/          TransactionDialog, ImportDialog, FirstRunDialog
│       ├── models/           SalesTableModel, SalesFilterProxyModel
│       └── widgets/          Card, KpiCard, ChartFactory, RankedList, Toast, DateRangeBar ...
├── legacy/                   the original console program, unchanged
├── tests/                    automated tests + the parity dataset
├── resources/                icons (SVG), dark stylesheet, Windows icon/version resource
├── data/sample_sales.csv     1,159 demo transactions (June to December 2026)
├── scripts/build-release.ps1 one-command Windows release package
├── docs/                     setup guide, architecture, verification report, screenshots
└── licenses/                 GPL/LGPL texts shipped with the release (for Qt)
```

## Known limitations

- **Windows verification:** Debug and Release desktop builds and the standalone deployed app were
  built and launched on Windows 11 with Qt 6.12.1 and MinGW 15.1.0. Three of five Windows test
  suites pass; `storage_tests` and `service_tests` have unresolved failures in permission-denied /
  failed-save scenarios. These failures are documented rather than described as passing.
- **Qt Charts is deprecated from Qt 6.10** in favour of Qt Graphs (which needs QML for 2D charts).
  It still ships and works; all chart code is isolated in `ChartFactory` so a later migration
  touches one file.
- CSV is a simple single-user format: two programs editing the same file at once is not supported
  (the app re-reads it on **Reload**).
- The original console program (in `legacy/`) cannot read item names that contain commas, because
  it splits lines at every comma. The new console app and the desktop app can.
- Excel dates in a 2-digit-year format (`08/11/25`) are not accepted; use a 4-digit year.
- The interface is in English only.

## Future improvements

- SQLite storage option for larger datasets and multi-user access.
- Inventory: stock levels per item and low-stock alerts.
- Profit analysis (cost price per item, margins).
- Comparison with the previous period on every KPI ("+12% vs last month").
- PDF export of reports; printing.
- Light theme and Urdu translation (Qt Linguist).
- Migration of charts to Qt Graphs.
- CI pipeline (GitHub Actions) that builds and tests on Windows for every commit.

## Licence

The source code is released under the [MIT License](LICENSE). The release package includes Qt,
used under the LGPL v3 / GPL v3 (Qt Charts); see [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).

**Developer:** Muhammad Abdullah Tariq · FAST NUCES Karachi, BS Business Analytics
