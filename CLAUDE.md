# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Overview

Filecalibur is a Qt 6 Widgets program in C++ that compares, cleans up and syncs folders by file hashes. It does not hash files itself: `hashdeep` writes a list of files with their hashes (a "collection"), and most menu entries turn one collection file into another. The README is the user manual. The main target is Windows; it also builds on Linux and Mac.

## Commands

```sh
sudo apt install qt6-base-dev qt6-l10n-tools hashdeep   # Ubuntu
mkdir -p build-linux && cd build-linux                  # build-* is gitignored
qmake6 ../src/Filecalibur.pro && make -j4
./Filecalibur
```

- Without a display, start it with `QT_QPA_PLATFORM=offscreen`. For test runs set `XDG_CONFIG_HOME` to a temporary folder, otherwise they change the user's settings in `~/.config/A. Untergasser/`.
- On Linux, enter program names without a path in the settings dialog (`hashdeep`, `meld`), because it turns every `/` into `\`.
- Translations: run `/usr/lib/qt6/bin/lupdate -no-recursive src -ts src/spreadsheet_de.ts`, translate the new texts in that file, then run `/usr/lib/qt6/bin/lrelease src/spreadsheet_de.ts`. The build does not generate the `.qm` file; it is checked in.
- Windows installer: `makensis Filecalibur.nsi`. `QTPATH` and `BUILDPATH` at the top must point to the installed Qt and to Qt Creator's release build. hashdeep and the WinMerge setup belong in `progs/` (see the Readme files there).
- Mac release: `Howto_Release_Mac.txt`.

## Tests

There are no automated tests and no linter. `test/Do_test.txt` is a manual test plan, and `test/hash_results/` holds the expected collections.

- Step 1: hash `test/core_folder` and `test/copy_two_changes` with md5 and sha1. Then use Modify Path to remove the folder path including its last slash, change `/` to `\` and sort.
- Steps 2 to 4 can be run one at a time and without hashdeep, starting from the checked-in `Test_1_copy_rel.txt` and `Test_1_core_rel.txt`:
  - 2: positive hashing of copy, with core as hash library
  - 3: negative hashing in both directions (`neg_copy_core` has core as hash library)
  - 4: duplicates in core
- Compare only the data rows. The `##` lines contain paths from the original Windows run, and the expected files have CRLF line endings.

## Architecture

- Each `MainWindow` shows one collection. Its `on_action…_triggered()` slots create a dialog, pass it the error dialog (`setErrDB`) and the current file (`setLoadFile`), and show it.
- The dialogs do the work themselves in `on_buttonBox_accepted()`: read the input file line by line, write the output file, emit `openResults(file)`. `MainWindow::updateTable(QString)` then shows the result, in a new `MainWindow` if the current one already has a table.
- A new operation needs a dialog (`.cpp`, `.h`, `.ui`), its three entries in `Filecalibur.pro`, an action in `mainwindow.ui` and a slot in `MainWindow`.
- Errors are collected in `DialogErrorMessage` with `newErr()` and `addLast()`. Nothing is shown until `checkForErrors()` is called.
- External programs run through `QProcess`: hashdeep in `MainWindow::run_hashdeep()`, the diff tool in `DialogDiffTool`, the folder sync in `DialogRsync` and `DialogRunRsync`. The sync uses `robocopy` on Windows and `rsync` elsewhere, with different arguments.
- Program paths and the last used folders are stored with `QSettings("A. Untergasser", "Filecalibur")`.

### Collection format

```
%%%% HASHDEEP-1.0
%%%% size,md5,sha1,filename
## comment lines
7,376db79840d2f5cc4939c2a528944f9a,d9a57edc26f4090c8e3142fc845a94f999bdf6bd,subfolder\one.txt
```

- Line 2 names the columns. The hashes in it differ between files, so look up the hash column in each file.
- The filename is the last column and may contain commas. Find it by counting the commas in line 2, not by splitting the row.
- Operations copy the first two lines and the `##` lines into the output, so every result is a valid collection again.
- There is no shared parser. The same code is repeated in the dialogs, in `MainWindow::readFileToMem()` and in `FileDataModel::data()`, so a change to the format handling has to be made in all of them.
- `dialogpositivehashing.cpp` and `dialognegativehashing.cpp` are identical except for names and one comparison. Change them together.

## Rules

- The text files in `src/` have CRLF line endings, except `spreadsheet_de.ts` and `files/license.txt`. `README.md` has CRLF and is Latin-1, not UTF-8. Keep this when editing.
- Slots are connected by object name (`on_<object>_<signal>`) or with `SIGNAL()`/`SLOT()` strings. A wrong name still compiles and only fails at runtime.
- "Delete Files from List" may only delete files inside the folder the user entered. Keep that check in front of every deletion.
- `robocopy` exit codes below 8 mean success, so a non-zero code is not always an error.
- The version number is set in `src/mainwindow.cpp` (`programVersion`) and in `Filecalibur.nsi` (`VERSION`).
- The user manual exists three times: `README.md`, `src/files/manual_en.htm` and `src/files/manual_de.htm`. When it is changed on request, change all three. Only the README has the install sections.
- `Filecalibur.nsi` lists every file separately for install and uninstall. A new file needs both entries.
