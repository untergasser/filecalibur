How to release Filecalibur
==========================

Prepare the release first. Then build it on Windows and Mac, test it
on Linux and publish it at the end. All systems must use the same
commit.

Prepare
-------
1. Set the new version number in two files:

   - `src/mainwindow.cpp`: `programVersion`
   - `Filecalibur.nsi`: `VERSION`

2. If texts of the program changed, update the translation on Linux
   (package `qt6-l10n-tools`). Run `lupdate`, translate the new texts
   in `src/spreadsheet_de.ts` and the plural forms in
   `src/spreadsheet_en.ts`, and then run `lrelease`:

   ```sh
   /usr/lib/qt6/bin/lupdate -no-recursive src -ts src/spreadsheet_de.ts
   /usr/lib/qt6/bin/lupdate -no-recursive src -pluralonly -ts src/spreadsheet_en.ts
   /usr/lib/qt6/bin/lrelease src/spreadsheet_de.ts src/spreadsheet_en.ts
   ```

3. For a newer version of Qt, WinMerge or RHash, change the number in
   all places:

   ```sh
   git grep -nE "6.12.1|2.16.60.2|1\.4\.7"
   ```

   In the section "Uninstall" of `Filecalibur.nsi` add a `Delete` line
   for the old WinMerge setup. It stays in the folder if a user
   installs the new version over the old one. Do the same for Qt
   files that the new setup no longer installs.

   For a newer version of Qt, also copy `qtbase_de.qm` from the
   folder `translations` of this Qt to `src`. It holds the German texts
   of Qt itself, like the buttons OK and Cancel.

4. Check that the links in the release text below work, and that the
   license conditions of Qt are met (see "Rules" in `CLAUDE.md`):

   ```sh
   wget --spider -nv <link>
   ```

5. Do the tests in `test/Do_test.txt`.

6. Commit and push everything.

Windows
-------
1. Install Git, Qt 6.12.1 with "MinGW 64-bit" and Qt Creator as
   described in `README.md`, and NSIS 3:  
   https://nsis.sourceforge.io/Download

2. Get the source code with Git Bash (`git clone` only the first
   time):

   ```sh
   git clone https://github.com/untergasser/filecalibur.git
   cd filecalibur
   git pull
   ```

3. Copy the other programs into these folders in `progs`. The files
   must be directly in them, not in a subfolder:

   - `progs\hashdeep`: all files from `md5deep-4.4.zip`  
     https://github.com/jessek/hashdeep/releases/download/v4.4/md5deep-4.4.zip
   - `progs\rhash`: `rhash.exe` and `rhash-doc.html` from
     `rhash-1.4.7-win64.zip`, its `ChangeLog` saved as `ChangeLog.txt`
     and the license saved as `COPYING.txt`  
     https://sourceforge.net/projects/rhash/files/rhash/1.4.7/  
     https://raw.githubusercontent.com/rhash/RHash/v1.4.7/COPYING
   - `progs\winmerge`: `WinMerge-2.16.60.2-x64-Setup.exe`  
     https://winmerge.org/downloads/

4. Open `src\Filecalibur.pro` in Qt Creator. Select the kit "Desktop
   Qt 6.12.1 MinGW 64-bit" and "Release", then choose Rebuild in the
   Build menu. The setup expects the program here:

   ```text
   src\build\Desktop_Qt_6_12_1_MinGW_64_bit_Release\release\Filecalibur.exe
   ```

   If it is somewhere else, change `BUILDPATH` at the top of
   `Filecalibur.nsi`. If Qt is not in `C:\Qt`, change `QTPATH`.

5. Right-click `Filecalibur.nsi` and select "Compile NSIS Script". It
   stops with an error if a file is missing. The setup is
   `Filecalibur-X.Y.Z-Setup.exe` in the main folder.

6. Test the setup, if possible on a computer without Qt: Install all
   parts, calculate hashes with hashDeep and with RHash and compare
   two collections with WinMerge. Then uninstall Filecalibur. The
   folder `C:\Program Files\Filecalibur` must be gone.

Mac
---
1. Update macOS, Xcode and Qt 6.12.1. Xcode must be in the
   Applications folder, otherwise the build fails.

2. Get the source code in the Terminal (`git clone` only the first
   time):

   ```sh
   git clone https://github.com/untergasser/filecalibur.git
   cd filecalibur
   git pull
   ```

3. Delete the old build folder, otherwise the build can crash:

   ```sh
   rm -rf build-mac
   ```

4. Run qmake and build the release for Intel and Apple Silicon:

   ```sh
   mkdir build-mac
   cd build-mac
   ~/Qt/6.12.1/macos/bin/qmake ../src/Filecalibur.pro CONFIG+=release QMAKE_APPLE_DEVICE_ARCHS="x86_64 arm64"
   make -j4
   ```

5. Deploy the app. This creates `Filecalibur.dmg` in `build-mac`:

   ```sh
   ~/Qt/6.12.1/macos/bin/macdeployqt Filecalibur.app -dmg
   ```

6. Test `Filecalibur.dmg`, if possible on a Mac without Qt: Open it,
   copy Filecalibur to the Applications folder and start it. Install
   the hash programs, enter their full paths in the settings and
   calculate hashes with both:

   ```sh
   brew install hashdeep rhash
   which hashdeep rhash
   ```

7. If something had to be changed, update the repository. Then build
   again on the other systems.

   ```sh
   cd ..
   git status
   git commit -a -m "mac changes"
   git push
   ```

Linux
-----
There is no package for Linux. The users build Filecalibur from the
source code, so test the steps of `README.md` with a fresh copy.

1. Install the tools (Ubuntu 26.04):

   ```sh
   sudo apt install git build-essential qt6-base-dev hashdeep rhash rsync meld
   ```

2. Build and start Filecalibur in an empty folder:

   ```sh
   git clone https://github.com/untergasser/filecalibur.git
   mkdir -p filecalibur/build-linux
   cd filecalibur/build-linux
   qmake6 ../src/Filecalibur.pro
   make -j4
   ./Filecalibur
   ```

3. Enter `meld` in the settings. Calculate hashes with hashDeep and
   with RHash and compare two collections with meld.

Publish
-------
1. Create the tag for the commit of the builds. `X.Y.Z` is the new
   version number:

   ```sh
   git tag vX.Y.Z
   git push origin vX.Y.Z
   ```

2. Open this page, select the tag and upload the setup for Windows
   (`Filecalibur-X.Y.Z-Setup.exe` in the main folder) and
   `Filecalibur.dmg`. GitHub
   adds the source code for Linux on its own.

   https://github.com/untergasser/filecalibur/releases/new

3. Briefly describe what changes for the users and add this text.
   The licenses of Qt, WinMerge and hashDeep require the links:

   ```text
   Filecalibur uses Qt 6.12.1 under the LGPLv3. Source code of Qt:
   https://download.qt.io/archive/qt/6.12/6.12.1/single/qt-everywhere-src-6.12.1.tar.xz

   The setup for Windows includes WinMerge 2.16.60.2 (GPLv2) and
   hashDeep 4.4 (parts are GPLv2). Source code of both:
   https://github.com/WinMerge/winmerge/releases/download/v2.16.60.2/winmerge-2.16.60.2-full-src.7z
   https://github.com/jessek/hashdeep/archive/refs/tags/v4.4.tar.gz
   ```

4. Download both files from the release page and check that they
   start.
