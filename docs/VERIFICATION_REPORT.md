# Verification report - version 2.0.0

This report separates what was **actually built and run** from what **could not be run** in the
development environment. Nothing below is claimed as tested unless it was executed.

## 1. Environment used

| Item | Value |
|---|---|
| Operating system | Ubuntu 24.04 (Linux, x86-64) in a cloud workspace |
| Compiler | GCC 13.3 (`-Wall -Wextra -Wpedantic`) |
| Qt | 6.4.2 (Widgets, Charts, Svg, Test) from Ubuntu packages |
| CMake / Ninja | 3.28 / 1.11 |
| Windows cross-compiler | MinGW-w64 GCC 13 (`x86_64-w64-mingw32-g++-posix`) |
| Not available | A Windows PC, Qt for Windows, Microsoft Excel |

The code only uses Qt APIs that exist in Qt 6.4 **and** in Qt 6.8+ (your target).

## 2. Build results

| Build | Result |
|---|---|
| Linux Debug (all targets incl. desktop app) | ✅ built, **0 warnings** |
| Linux Release (all targets) | ✅ built, **0 warnings** |
| Linux Debug with AddressSanitizer + UndefinedBehaviorSanitizer | ✅ built; all tests and the full GUI screenshot run reported **no memory or UB errors** |
| **Windows (MinGW-w64 cross-compile):** backend library, `ledger_console.exe`, `legacy_console.exe`, `core_tests.exe`, `storage_tests.exe`, `service_tests.exe` | ✅ compiled and linked, **0 warnings** (this checks the Windows-only code: Documents/AppData lookup, wide-character file paths, `localtime_s`) |
| Windows resource file (`app.rc`: icon + version info) | ✅ compiled with `windres` |
| **Windows desktop app (`DailySalesLedger.exe`)** | ⚠️ **not built here**: Qt for Windows cannot be installed in this environment. `scripts/build-release.ps1` builds it and runs all tests on your PC |
| Running the Windows `.exe` tests | ⚠️ not run: Wine crashed on start-up in this container |
| `windeployqt` packaging | ⚠️ not run (Windows-only tool); configured through `qt_generate_deploy_app_script` + `cmake --install` |

## 3. Automated tests (executed)

`ctest` result in Debug, Release and sanitizer builds: **100% tests passed, 0 tests failed out of 5**.

| Suite | Checks | Result |
|---|---|---|
| `core_tests` | 193 | ✅ all passed |
| `storage_tests` | 109 as administrator / **113 as a normal user** | ✅ all passed |
| `service_tests` | 124 as administrator / **135 as a normal user** | ✅ all passed |
| `legacy_compatibility` | original ↔ new program, both directions | ✅ passed |
| `gui_tests` (Qt Test, headless) | 10 test functions | ✅ all passed |

Permission tests (read-only folder, unreadable file) are skipped automatically when run as
administrator/root, because such accounts ignore file permissions. They were therefore also run
as a normal user, where they executed and passed (the higher counts above).

### Coverage of the 23 requested test areas

| # | Area | Where |
|---|---|---|
| 1 | Adding transactions | `core_tests: SalesLedger`, `service_tests: Persistence`, `gui_tests` |
| 2 | Updating transactions | `core_tests`, `service_tests`, `gui_tests: dashboardUpdatesAfterAddEditDelete` |
| 3 | Deleting transactions | `core_tests`, `service_tests` (single + several), `gui_tests` |
| 4 | Searching transactions | `core_tests` (case-insensitive), `gui_tests` (item and #ID search) |
| 5 | Duplicate IDs | `core_tests`, `service_tests`, `storage_tests` (repeated within a file), `gui_tests` |
| 6 | Invalid dates | `core_tests: Validation` (leap years, 31 April, 13th month...), `storage_tests` |
| 7 | Invalid quantities | `core_tests`, `storage_tests` |
| 8 | Invalid prices | `core_tests: Money` (3 decimals, negative, overflow, above maximum) |
| 9 | Empty datasets | `core_tests: trends and empty data`, `gui_tests: emptyLedgerShowsZeros` |
| 10 | Revenue calculations | `core_tests` parity with the original program (PKR 8,569.98) |
| 11 | Average transaction value | `core_tests` (856.998 → 857.00 like the original), `gui_tests` |
| 12 | Daily reporting | `core_tests` (2025-11-02: 2 sales, 1,120.00, 17 units) |
| 13 | Monthly reporting | `core_tests` (2025-12: 5 sales, 4,299.98, 19 units) |
| 14 | Payment-method analysis | `core_tests` (41.07% / 54.26% / 4.67% like the original), `storage_tests` report export |
| 15 | Best-selling items | `core_tests` (ranking incl. ties identical to the original; top by revenue) |
| 16 | CSV import | `storage_tests: row checking`, `service_tests: Import` |
| 17 | CSV export | `service_tests: Export`, `storage_tests: ReportExporter` |
| 18 | Import/export round trip | `storage_tests: round trip` (commas, quotes, Urdu, accents, maximum values; byte-identical rewrite) |
| 19 | Original CSV compatibility | `storage_tests`, `legacy_compatibility` |
| 20 | Persistence after restart | `service_tests`, `gui_tests: dataSurvivesRestart` |
| 21 | Missing files | `storage_tests`, `service_tests` (missing data file = empty ledger; missing import file = error) |
| 22 | Malformed CSV records | `storage_tests` (9 kinds of bad rows, line numbers), `service_tests: damaged data file` |
| 23 | Permission and locked-file errors | `storage_tests: safe saving`, `service_tests: failed save is undone` (read-only folder, folder in place of file, unreadable file) |

## 4. Features tested by hand (executed, on Linux)

**Desktop app, driven with real keyboard and mouse input** on a virtual display (Xvfb + xdotool):

| Scenario | Result |
|---|---|
| First launch shows the welcome dialog; "Get started" creates settings and keeps an empty ledger | ✅ |
| Ctrl+N opens the form; typing `Kashmiri Chai, large`, quantity 3, price 250.75 and Enter saves it | ✅ file contains `1,2026-12-09,"Kashmiri Chai, large",3,250.75,Cash,752.25` |
| Saving with an empty item name | ✅ red field + "Item name cannot be empty.", dialog stays open |
| Delete key shows a confirmation with the record details; Esc cancels | ✅ record kept |
| Closing and restarting the app | ✅ record, dashboard KPIs and charts restored |

**Desktop app, every page and dialog rendered** with the sample data (the screenshots in
`docs/screenshots/`) and reviewed visually. Layout problems found during review (clipped labels,
doubled text in payment pills, cramped tables) were fixed before the final screenshots.

**Console app** (`ledger_console`), scripted session: add, duplicate ID rejected, invalid ID
rejected, quantity 0 rejected, view, update, search, import (with a regional-date row reported by
line number), summary, daily report, monthly report, best sellers, payment analysis, exit.
✅ All outputs and the resulting `data.csv` were correct.

## 5. CSV compatibility results

| Check | Result |
|---|---|
| New app reads a file in the original format (10 rows) | ✅ all 10 loaded, no issues |
| New app reports the same figures as the original program | ✅ revenue 8,569.98; units 51; average 857.00; highest #8 (1,800.00); daily and monthly totals; item ranking incl. ties; payment percentages |
| Original program reads a file written by the new app (BOM, CRLF) | ✅ "Loaded 10 record(s)", no rejected rows, same totals and payment analysis |
| Writing the same records again | ✅ identical layout to the original writer (plus BOM and CRLF) |
| Excel variants: quotes, BOM, semicolons, Windows-1252, `1,250.00`, `PKR 80`, rearranged columns, `08/11/2025` (with option), date with time | ✅ covered by `storage_tests` |
| Opening exported files in Microsoft Excel | ⚠️ not tested (Excel not available). Files use the standard Excel CSV conventions (UTF-8 BOM, CRLF, RFC 4180 quoting) |

## 6. Known limitations

* The desktop `.exe` was not built or run on Windows here (see section 2). The first run of
  `scripts\build-release.ps1` on your PC is the Windows verification; it stops if any test fails.
* Developed against Qt 6.4; your Qt (6.8 to 6.11) may print deprecation warnings for Qt Charts.
  Qt Charts still works; chart code is isolated in `ChartFactory`.
* MSVC is configured in `CMakeLists.txt` but was not compiled.
* The original program cannot read item names containing commas (it splits at every comma).
* Fonts: on Linux the screenshots use Inter; on Windows the app uses Segoe UI, so text widths
  differ slightly from the screenshots.

## 7. Exact commands for Windows 11 (VS Code terminal)

```powershell
cd C:\Projects\DailySalesLedger
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
.\build\debug\src\ui\DailySalesLedger.exe

# distributable package
.\scripts\build-release.ps1
```

Set-up of Qt, MinGW, CMake and Ninja: see `docs/WINDOWS_SETUP.md`.


## 8. Windows 11 verification (9 December 2026)

This section records the subsequent native Windows run. It supplements, and does not overwrite,
the original Linux results above.

| Item | Verified value |
|---|---|
| Operating system | Windows 11 x64 |
| Qt | 6.12.1 (`C:\Qt\6.12.1\mingw_64`) |
| Compiler | Qt-bundled MinGW-w64 15.1.0 |
| CMake / Ninja | CMake 4.5.1 / Ninja 1.12.1 |
| Debug build | Succeeded |
| Release build | Succeeded |
| Standalone deployment | `windeployqt` deployment launched successfully |
| PATH isolation check | App launched after Qt and MinGW directories were removed from the active `PATH` |

### Native Windows test results

| Suite | Result |
|---|---:|
| `core_tests` | PASS |
| `storage_tests` | FAIL — 110/113 checks passed (3 failures) |
| `service_tests` | FAIL — 124/135 checks passed (11 failures) |
| `legacy_compatibility` | PASS |
| `gui_tests` | PASS |

Overall, **3 of 5 test suites pass on Windows**. The failing checks concern simulated permission-denied,
unreadable-file and failed-save/rollback scenarios. The exact cause has not been established; these
results must not be dismissed as harmless Windows-only test differences without further diagnosis.

The desktop application was manually exercised for adding, editing and deleting transactions and
checking that dashboard and report values update. The deployed executable also launched from the
`dist` folder and during the PATH-isolation check above. This is a same-machine deployment check,
not verification on a separate clean Windows PC.

### Packaging notes

The release archive includes the application executable and Qt/MinGW runtime dependencies deployed
by `windeployqt`. The source project's `LICENSE`, `THIRD_PARTY_NOTICES.md`, and `licenses/` texts
should accompany the executable in the distributable archive. Qt deployment emitted warnings that
`dxcompiler.dll` / `dxil.dll` were not found and that `qopensslbackend.dll` was skipped; the app
launched successfully in the tested scenarios. These warnings are recorded, not claimed to be
universally harmless for every possible feature or environment.
