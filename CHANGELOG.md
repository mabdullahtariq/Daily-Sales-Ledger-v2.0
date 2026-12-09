# Changelog

## 2.0.0 - Desktop edition (2026-12)

Complete upgrade of the original console program into a layered C++ application.

### Added
- **Qt 6 desktop application** with a dark, modern interface: Dashboard, Transactions, Reports,
  Settings and About pages, sidebar navigation and a live "saved" status indicator.
- **Dashboard**: revenue, transactions, units and average-sale KPI cards; daily/monthly revenue
  chart; payment-method doughnut; top items by quantity or revenue; recent transactions;
  date-period filter.
- **Transactions**: searchable, sortable table with payment and date filters, add/edit form with
  live validation and total, multi-select delete with confirmation, export of the visible rows.
- **Reports**: date range + daily/monthly grouping, transaction summary, revenue trend,
  payment comparison, best-selling products, quantity-versus-revenue table, CSV report export.
- **Settings**: data-file location (change/move/open), CSV import with a preview and per-row
  error list, export, sample data, dated backups, restore, delete-all with backup.
- **First-launch welcome** that finds an existing `sales.csv` from the original program and
  offers to import it.
- **New console app** (`ledger_console`) with the original 13-option menu, built on the same backend.
- **Automated tests**: core, storage, service, GUI and an original-vs-new compatibility test.

### Changed
- Business logic moved out of `main()` into reusable classes (`SalesLedger`, `ReportService`,
  `LedgerService`) with no screen or file I/O mixed in.
- Money is stored as whole paisa (integer cents): totals are always exact; prices with more than
  2 decimal places are rejected instead of being silently rounded.
- The fixed 500-record array was replaced by `std::vector` (no record limit).
- Item names may now contain commas and quotation marks (written in quotes, as Excel expects).

### Fixed (problems found in the original program)
- A failed save no longer leaves memory and file out of step: the change is undone and reported.
- Saving is crash-safe (temporary file + rename) and keeps the previous version as `sales.csv.bak`.
- CSV files with quoted values, a UTF-8 BOM, semicolons or Excel's regional date format can be imported.
- Rows that cannot be loaded are reported with their line number and reason, and a full copy of
  the original file is kept before anything is saved, so no data is ever lost.
- The data file no longer depends on the folder the program was started from.

## 1.0.0 - Console edition

The original single-file, menu-driven C++ program (kept unchanged in `legacy/`).
