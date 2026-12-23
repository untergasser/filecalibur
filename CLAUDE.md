# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Most important concept

hashdeep writes a list of the files in a folder with their hashes. Filecalibur works only with these lists: it compares them by hash and writes the result to a new list. Only the Dangerous Tools change real files. In the end files are deleted based on these lists, so no step may lose an entry, change one unnoticed or work wrongly. This comes before speed and convenience.

- Read lists only with `CollectionReader` and write them only with `CollectionWriter` (`src/collection.h`). The reader refuses a damaged list as a whole, the writer replaces a file only when everything is complete.
- In doubt stop with a message and write no result. Never skip, repair or guess an entry, and never show an old file as the new result.
- A file may be in a list only once, otherwise it looks like a duplicate of itself and gets deleted although no duplicate stays. That is why links are not hashed and the same path twice is no duplicate.
- All empty files have the same hash, but they do not count as duplicates: never output them as duplicates or match them by hash. Positive and Negative Hashing leave them out or compare them by path, as the user chooses. Complete Hashing leaves them out and shows their number.
- If a path is listed with different contents, the user decides which entry is valid: call `DialogPathConflicts::solve()` before comparing entries instead of stopping or choosing one.
- Real files are changed only in `DialogDeleteFiles`, `DialogDelEmptyDir`, `DialogRunRsync` and `DialogCopyFiles`. The last one only adds files: it never overwrites one, and a file gets its name only when it is complete (`FileCopier`). A file is deleted only if it really is inside the chosen folder (`isInFolder()`), not behind a link, and still has the size from the list (`whyNotDelete()`). Its content is not hashed again, on purpose. By default it goes to the trash. If that fails, the file stays, it is never deleted instead.
- Files in the trash are left out of new lists (`isInTrash()`). They would count as duplicates, and the real file could be deleted because of them.
- Check every change to lists or deleting with dummy files: output over the input, damaged lists, a full disk, links, unusual names.

## Terms

Use these terms the same way in program texts, translations and manuals:

- Duplicates (German: Dubletten) are files with the same hash. Copies (Kopien) are files with the same name that can have a different content, like a file and its backup. Filecalibur compares hashes, so it nearly always deals with duplicates: never call them copies.
- English: "directory" in program texts, US spelling, hashDeep and RHash, Test File and Hash File. Window titles, menus, buttons and column headers in Title Case, labels, check boxes and messages in sentence case.
- German: Ordner, Festplatte, Werkzeug, Hashtypen, Eingabedatei and Ausgabedatei, TEST-Datei and HASH-Datei. Menus, buttons and check boxes in the infinitive ("Dubletten finden", "Datei auswählen"), labels as instructions ("Wähle die Eingabedatei aus, ...").

## Overview

Filecalibur is a Qt 6 Widgets program in C++ that compares, cleans up and syncs folders by file hashes. It does not hash files itself: `hashdeep` or `rhash` writes a list of files with their hashes (a "collection"), and most menu entries turn one collection file into another. The README is the user manual. The main target is Windows; it also builds on Linux and Mac.

## Commands

```sh
sudo apt install qt6-base-dev qt6-l10n-tools hashdeep rhash   # Ubuntu
mkdir -p build-linux && cd build-linux                        # build-* is gitignored
qmake6 ../src/Filecalibur.pro && make -j4
./Filecalibur
```

- Without a display, start it with `QT_QPA_PLATFORM=offscreen`. For test runs set `XDG_CONFIG_HOME` to a temporary folder, otherwise they change the user's settings in `~/.config/A. Untergasser/`.
- On Linux, enter `meld` in the settings dialog at the first start, its default is a Windows path.
- Translations: run `/usr/lib/qt6/bin/lupdate -no-recursive src -ts src/spreadsheet_de.ts` and the same with `-pluralonly -ts src/spreadsheet_en.ts`, translate the new texts and the English plural forms, then run `/usr/lib/qt6/bin/lrelease src/spreadsheet_de.ts src/spreadsheet_en.ts`. The build does not generate the `.qm` files; they are checked in. `src/qtbase_de.qm` has the German texts of Qt itself and comes from the Qt of the release.
- Windows installer: `makensis Filecalibur.nsi`. `QTPATH` and `BUILDPATH` at the top must point to the installed Qt and to Qt Creator's release build. hashdeep, RHash and the WinMerge setup belong in `progs/` (see the Readme files there).
- Releases for Windows, Mac and Linux: `Howto_Release.md`.

## Tests

There are no automated tests and no linter. `test/Do_test.txt` is a manual test plan, and `test/hash_results/` holds the expected collections.

- Step 1: hash `test/core_folder` and `test/copy_two_changes` with md5 and sha1. Then use Modify Path to remove the folder path including its last slash, change `/` to `\` and sort.
- Steps 2 to 4 can be run one at a time and without hashdeep, starting from the checked-in `Test_1_copy_rel.txt` and `Test_1_core_rel.txt`:
  - 2: positive hashing of copy, with core as hash library
  - 3: negative hashing in both directions (`neg_copy_core` has core as hash library)
  - 4: duplicates in core
- Compare only the data rows. The `##` lines contain paths from the original Windows run. On Windows also ignore the line endings, because Filecalibur writes CRLF there.

## Architecture

- Each `MainWindow` shows one collection. Its `on_action…_triggered()` slots create a dialog, pass it the error dialog (`setErrDB`) and the current file (`setLoadFile`), and show it.
- The dialogs do the work themselves in `on_buttonBox_accepted()`: read the input with `CollectionReader`, write the output with `CollectionWriter`, and only after success emit `openResults(file)`. `MainWindow::updateTable(QString)` then shows the result, in a new `MainWindow` if the current one already has a table.
- A new operation needs a dialog (`.cpp`, `.h`, `.ui`), its three entries in `Filecalibur.pro`, an action in `mainwindow.ui` and a slot in `MainWindow`.
- A dialog calls `mayOverwrite()` before it writes a file, because a typed name was not checked by the file dialog, and `mayDiscardDecisions()` before unsaved decisions of the user are lost.
- Errors are collected in `DialogErrorMessage` with `newErr()` and `addLast()`. Nothing is shown until `checkForErrors()` is called; `report()` does both.
- hashdeep or RHash writes to `MainWindow`, which saves the list as `<name>.part` and renames it only when it is complete, because they report success even if the disk was full.
- For the same folder the lists of hashdeep and RHash must be equal. RHash writes only the entries, hashes links as well and reads its own settings file, so `MainWindow` adds the first lines, leaves out the links and gives it an empty settings file.
- External programs run through `QProcess`: hashdeep and RHash in `MainWindow::runHashes()`, the diff tool in `DialogDiffTool`, the folder sync in `DialogRsync` and `DialogRunRsync`. The sync uses `robocopy` on Windows and `rsync` elsewhere, with different arguments.
- Program paths and the last used folders are stored with `QSettings("A. Untergasser", "Filecalibur")`.

### Collection format

```
%%%% HASHDEEP-1.0
%%%% size,md5,sha1,filename
## comment lines
7,376db79840d2f5cc4939c2a528944f9a,d9a57edc26f4090c8e3142fc845a94f999bdf6bd,subfolder\one.txt
```

- Line 2 names the columns. The hashes in it differ between files, so look up the hash column in each file. All hashes are in `knownHashes()` (`src/hashtypes.cpp`). Short ones like CRC32 must not be added, different files could have the same one.
- The filename is the last column and may contain commas. hashdeep writes it in UTF-8, also on Windows.
- Operations copy the first two lines and the `##` lines into the output, so every result is a valid collection again.
- An operation that saves the files to keep and the files to delete as two lists must write `keepListLine()` and `deleteListLine()` into them, otherwise "Delete Files from List" cannot warn of the wrong list.
- `dialogpositivehashing.cpp` and `dialognegativehashing.cpp` are identical except for names, one comparison and the warning about files that are in both lists. Change them together, their .ui files too.

## Rules

- All text files are ASCII or UTF-8 and have LF line endings (set in `.gitattributes`).
- Slots are connected by object name (`on_<object>_<signal>`) or with `SIGNAL()`/`SLOT()` strings. A wrong name still compiles and only fails at runtime.
- Tables of collection entries show the row number and size on the left, then all hashes, and the filename as the last column, because its length varies.
- Create Hashes always writes full paths, without an option for relative ones. Modify Path shows the path that all files share, so that it can be removed later.
- "Delete Files from List" deletes every path of the list. Several files with the same content in it are the normal case, because this is how duplicates are removed. It does not ask about them and does not check the duplicate that stays.
- "Sync Directories" makes the content of the target directory look like the content of the source directory, on all systems and whatever their names are. That is why `rsync` gets the source with a slash at the end.
- Links are left out of a sync on all systems, `robocopy` needs `/XJ` for this. This does not cover links in the target: `robocopy` may go through them and delete files outside of the target, so on Windows a sync with such links must not start (`SyncPreview::dangerousLinks()`).
- `robocopy` exit codes below 8 mean success, so a non-zero code is not always an error.
- Sort paths only with `sortKey()` (`src/pathorder.h`) and not with the rules of the system, so that lists from different computers have the same order. Directories come first, only Find Duplicates sorts the files of a directory first, because there the first file stays.
- Texts with a number of things use `tr("... %n ...", nullptr, n)` and get plural forms in both .ts files, so that "1 files" never appears.
- The version number is set in `src/mainwindow.cpp` (`programVersion`) and in `Filecalibur.nsi` (`VERSION`).
- The user manual exists three times: `README.md`, `src/files/manual_en.htm` and `src/files/manual_de.htm`. When it is changed on request, change all three. Only the README has the main concept and the install sections.
- `Filecalibur.nsi` lists every file separately for install and uninstall. A new file needs both entries.
- Filecalibur is GPLv3 and uses Qt under the LGPLv3. Check these conditions often, at least before every release and after every Qt update: no commercial Qt, no changed Qt source, Qt and its license named in the About dialog, `README.md` and both manuals, both license texts in `src/files/license.txt`.
- The same four places and the release text in `Howto_Release.md` link to the source code of Qt (`grep -rn qt-everywhere-src .`). Check the link just as often with `wget --spider -nv`: it must work and fit the Qt version in `Filecalibur.nsi` and `Howto_Release.md`.
