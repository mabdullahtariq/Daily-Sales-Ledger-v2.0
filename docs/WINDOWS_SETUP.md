# Windows 11 setup and build guide

This guide assumes **nothing is installed yet**. It takes about 30-45 minutes, most of it waiting
for downloads. Everything comes from one installer (Qt), so the compiler, CMake, Ninja and Qt
always match each other.

---

## 1. Install Qt 6, the compiler and the build tools

1. Create a free Qt account at <https://www.qt.io> (needed by the installer).
2. Download the **Qt Online Installer for Windows (open source)** from <https://www.qt.io/download-qt-installer-oss>.
3. Run it, log in, accept the open-source obligations, and choose **Custom installation**.
4. Keep the installation folder **`C:\Qt`**.
5. Tick these components (open the tree with the little arrows):

   | Section | Component |
   |---|---|
   | **Qt → Qt 6.x** (the newest 6.x; at least 6.8) | **MinGW 15.1.0 64-bit** |
   | Qt → Qt 6.x → **Additional Libraries** | **Qt Charts** |
   | **Build Tools** | **MinGW 15.1.0 64-bit** |
   | Build Tools | **CMake** |
   | Build Tools | **Ninja** |

   Qt SVG is installed together with the MinGW kit. You do not need Qt Creator, Android, WebAssembly
   or the other kits; untick them to save several GB.
6. Finish the installation.

> **Why MinGW and not MSVC?** Qt's installer brings its own MinGW compiler, so you do not need
> Visual Studio (several GB). The build files also contain MSVC settings, but the MSVC
> configuration has not been tested; MinGW is the recommended and verified route.

## 2. Set the environment variables (one time)

Open **Start → "Edit environment variables for your account"**.

1. **New...** user variable:
   - Name: `QT_DIR`
   - Value: `C:\Qt\6.12.1\mingw_64` (use the version folder that exists on your PC)
2. Select **Path → Edit → New** and add these four lines (check the exact names in `C:\Qt\Tools`):
   ```
   C:\Qt\6.12.1\mingw_64\bin
   C:\Qt\Tools\mingw1510_64\bin
   C:\Qt\Tools\CMake_64\bin
   C:\Qt\Tools\Ninja
   ```
3. Click OK on every window. **Close and reopen** VS Code and any terminal.

Check it in a new PowerShell window:

```powershell
g++ --version        # use the MinGW compiler bundled with your selected Qt kit
cmake --version      # CMake 3.21 or newer
ninja --version      # Ninja
echo $env:QT_DIR     # C:\Qt\6.12.1\mingw_64
```

> If another `g++` (for example from MSYS2 or Code::Blocks) appears first, move the Qt MinGW line
> to the top of `Path`. Mixing compilers causes link errors or crashes at start-up.

## 3. Install VS Code extensions

In VS Code open **Extensions (Ctrl+Shift+X)** and install:

- **C/C++** (Microsoft) - IntelliSense and debugging
- **CMake Tools** (Microsoft) - configure, build and run with CMake presets

When you open the project folder, VS Code suggests both automatically (`.vscode/extensions.json`).

Optional: **Git for Windows**, for version control and GitHub:

```powershell
winget install --id Git.Git -e
```

## 4. Get the project and keep a backup

```powershell
# Example location
cd C:\Projects
# unzip DailySalesLedger.zip here, or: git clone https://github.com/<you>/DailySalesLedger.git
cd DailySalesLedger
```

Your original program is preserved inside the project in `legacy\DailySalesLedger.cpp` (it is also
built as `legacy_console.exe`). Keep your old project folder as it is, as an extra backup.

## 5. Build and run (development build)

Open the folder in VS Code (**File → Open Folder**), then open the terminal (**Ctrl+`**):

```powershell
cmake --preset debug -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw1510_64/bin/g++.exe"  # configure with Qt compiler
cmake --build --preset debug     # compile everything
ctest --preset debug             # run all automatic tests
```

Windows verification status (tested 9 December 2026): Debug and Release builds succeeded.
`core_tests`, `legacy_compatibility` and `gui_tests` pass. `storage_tests` and `service_tests`
currently fail some permission-denied / failed-save checks (3 failures in storage; 11 in service).
The root cause has not yet been established. Do not report Windows as 5/5 passing. See
`docs/VERIFICATION_REPORT.md` for the detailed breakdown.

Run the programs:

```powershell
.\build\debug\src\ui\DailySalesLedger.exe   # the desktop app
.\build\debug\ledger_console.exe             # the new console app (same data)
.\build\debug\legacy_console.exe             # the original program
```

**Using the VS Code buttons instead:** in the blue status bar choose the configure preset
**Debug (Qt + MinGW)**, then click **Build**, choose the target **DailySalesLedger**, and click
the **Run** button. To debug with breakpoints, use the bug icon next to Run.

## 6. Bring in your existing `sales.csv`

On the first start the welcome dialog looks for a `sales.csv` from the original program (next to
the program, in Documents, Desktop and Downloads). Choose **Import records from an existing
sales.csv** (or Browse to it). The import shows a preview first and never overwrites anything.

Your data is then kept in `Documents\DailySalesLedger\sales.csv` (changeable in **Settings**).

## 7. Build the distributable package

The release script runs the complete test suite and stops if any test fails. Because two Windows
test suites currently have unresolved failures, the script is **not currently a verified way to
produce the release**.

The tested standalone app was packaged manually with `windeployqt`. From the project root, after
building Release, use:

```powershell
cmake --preset release -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw1510_64/bin/g++.exe"
cmake --build --preset release
New-Item -ItemType Directory -Force dist\manual | Out-Null
Copy-Item build\release\src\ui\DailySalesLedger.exe dist\manual\
& "$env:QT_DIR\bin\windeployqt.exe" --release --compiler-runtime --dir dist\manual dist\manual\DailySalesLedger.exe
Copy-Item LICENSE, THIRD_PARTY_NOTICES.md dist\manual\
Copy-Item -Recurse licenses dist\manual\licenses
Compress-Archive -Path dist\manual\* -DestinationPath dist\DailySalesLedger-Windows-v2.0.0.zip -Force
```

The packaged application launched on the same Windows 11 machine after Qt and MinGW were removed
from the active `PATH`. This is not a test on a separate clean PC. Include the licence files in any
release archive.

## 8. Troubleshooting

| Problem | Fix |
|---|---|
| `Could not find a package configuration file provided by "Qt6"` | `QT_DIR` is not set or points to the wrong folder. It must contain `lib\cmake\Qt6`. Reopen VS Code after changing it. |
| CMake warns that Qt was not found, and only the console app is built | Same as above. The backend and console app still build without Qt. |
| `Qt6Core.dll was not found` / `Qt6Charts.dll was not found` when starting the debug .exe | `%QT_DIR%\bin` is not on `PATH`, or VS Code was not restarted. The release package does not need this. |
| `Charts` component not found | Run `C:\Qt\MaintenanceTool.exe` → Add or remove components → Qt 6.x → Additional Libraries → **Qt Charts**. |
| `undefined reference to ...` or crash on start-up | Two different MinGW compilers are mixed. Delete the `build` folder and make sure `C:\Qt\Tools\mingw1510_64\bin` is first in `Path`. |
| VS Code uses the wrong compiler | Use the presets (status bar → configure preset → **Debug (Qt + MinGW)**), then *CMake: Delete Cache and Reconfigure*. |
| "The change was not saved and has been undone" | The data file is open in Excel (Excel locks it). Close it in Excel and try again. Nothing was lost. |
| Import rejects every date | The file uses Excel's regional date format. Choose **DD/MM/YYYY** (or MM/DD/YYYY) in the import dialog. |
| Deprecation warnings about Qt Charts with Qt 6.10+ | Expected: Qt Charts is deprecated in favour of Qt Graphs but still fully works. |

## 9. Publish on GitHub

1. Confirm the copyright and developer/academic details in `LICENSE` and `CMakeLists.txt`
   (`APP_DEVELOPER`, `APP_ACADEMIC_INFO`). If you change the CMake values, rebuild the app so the
   About page and executable metadata match the source.
2. Create an empty repository on GitHub (no README, no licence; the project already has them).
3. In the project folder:
   ```powershell
   git init
   git add .
   git commit -m "Daily Sales Ledger 2.0: Qt desktop app, shared C++ backend, tests"
   git branch -M main
   git remote add origin https://github.com/<your-user>/DailySalesLedger.git
   git push -u origin main
   ```
   `.gitignore` keeps build folders, release packages and your own `sales.csv` out of the repository.
4. After the Windows test failures are resolved and the release package is rebuilt, create a
   GitHub **Release** (tag `v2.0.0`) and attach the tested ZIP.
