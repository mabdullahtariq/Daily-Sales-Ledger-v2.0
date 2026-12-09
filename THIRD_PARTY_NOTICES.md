# Third-party notices

Daily Sales Ledger's own source code is released under the **MIT License** (see `LICENSE`).

The desktop application is built with the **Qt framework** by The Qt Company and the Qt Project
(<https://www.qt.io>). Qt is not part of this repository; it is installed separately (see
`docs/WINDOWS_SETUP.md`) and, in the Windows release package, its DLLs are copied next to the
program by `windeployqt`.

| Qt module used | Licence (open-source option) | Used for |
|---|---|---|
| Qt Core, Qt Gui, Qt Widgets | GNU LGPL v3 | Windows, dialogs, tables, layouts |
| Qt Svg | GNU LGPL v3 | Drawing the icons |
| Qt Charts | GNU GPL v3 | Revenue, payment and product charts |
| Qt Test (tests only, not shipped) | GNU LGPL v3 | Automatic GUI tests |

## What this means for this project

* **Source code (this repository): MIT.** MIT-licensed code may be combined with GPL code.
* **The release package (the .exe with Qt):** because it includes Qt Charts, the combined program
  as distributed is covered by the terms of the **GNU GPL v3**. This project meets those terms by:
  * publishing the complete source code (this repository),
  * shipping the licence texts with the package (`licenses/GPL-3.0.txt`, `licenses/LGPL-3.0.txt`),
  * linking Qt dynamically (Qt's DLLs sit next to the .exe and can be replaced by the user).
* Qt's own source code is available from <https://download.qt.io/official_releases/qt/>.

If you want to distribute a closed-source version, you would need to replace Qt Charts (for example
with your own chart drawing code) or obtain a commercial Qt licence.

*This summary is provided for information and is not legal advice.*

## Fonts

The app uses the fonts already installed on the computer (Segoe UI on Windows). No fonts are bundled.

## Icons

All icons in `resources/icons/` were drawn for this project and are covered by the MIT License.
