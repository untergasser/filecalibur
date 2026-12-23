!define VERSION "1.0.0"
!define NAME "Filecalibur"
!define UNINSTREG "Software\Microsoft\Windows\CurrentVersion\Uninstall\Filecalibur"
!define QTPATH "C:\Qt\6.12.1\mingw_64\bin\"
!define BUILDPATH "src\build\Desktop_Qt_6_12_1_MinGW_64_bit_Release\release\"
!define WINMERGE "WinMerge-2.16.60.2-x64-Setup.exe"

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "WinVer.nsh"

Name "${NAME} ${VERSION}"
OutFile "Filecalibur-${VERSION}-Setup.exe"
InstallDir "$PROGRAMFILES64\Filecalibur"
InstallDirRegKey HKLM "Software\Filecalibur" "Install_Dir"
RequestExecutionLevel admin
!define MUI_ABORTWARNING
!define MUI_ICON "src\files\Logo_128.ico"

; Show the dialogs
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES  
!insertmacro MUI_LANGUAGE "English"

Function .onInit
	${IfNot} ${AtLeastWin10}
		MessageBox MB_OK "Filecalibur needs Windows 10 (version 1809) or newer."
		Quit
	${EndIf}
FunctionEnd

; Copy the files
Section "Filecalibur" Filecalibur
    SectionIn RO
    SetOutPath "$INSTDIR"
    File ${QTPATH}libgcc_s_seh-1.dll
    File ${QTPATH}libstdc++-6.dll
    File ${QTPATH}libwinpthread-1.dll
    File ${QTPATH}Qt6Core.dll
    File ${QTPATH}Qt6Gui.dll
    File ${QTPATH}Qt6Widgets.dll

    File ${BUILDPATH}Filecalibur.exe
    File src\files\Logo_128.ico
    File src\files\license.txt

	SetOutPath "$INSTDIR\platforms"
    File ${QTPATH}..\plugins\platforms\qminimal.dll
    File ${QTPATH}..\plugins\platforms\qoffscreen.dll
    File ${QTPATH}..\plugins\platforms\qwindows.dll

	SetOutPath "$INSTDIR\styles"
    File ${QTPATH}..\plugins\styles\qmodernwindowsstyle.dll

	SetOutPath "$INSTDIR\imageformats"
    File ${QTPATH}..\plugins\imageformats\qico.dll
	
	SetOutPath "$INSTDIR\winmerge"
    File progs\winmerge\${WINMERGE}

	; Start menu link
	createDirectory "$SMPROGRAMS\Filecalibur"
	createShortCut "$SMPROGRAMS\Filecalibur\Filecalibur.lnk" "$INSTDIR\Filecalibur.exe" "" "$INSTDIR\Logo_128.ico"
	createShortCut "$DESKTOP\Filecalibur.lnk" "$INSTDIR\Filecalibur.exe" "" "$INSTDIR\Logo_128.ico"
  
    ; Save installation path in registry
    WriteRegStr HKLM SOFTWARE\Filecalibur "Install_Dir" "$INSTDIR"
  
    ; This is required for correct information in the uninstall page
    WriteRegStr HKLM "${UNINSTREG}" "DisplayName" "${NAME}"
	WriteRegStr HKLM "${UNINSTREG}" "DisplayVersion" "${VERSION}"
    WriteRegStr HKLM "${UNINSTREG}" "Publisher" "A. Untergasser"
    WriteRegStr HKLM "${UNINSTREG}" "URLInfoAbout" "https://github.com/untergasser/filecalibur/"
    WriteRegStr HKLM "${UNINSTREG}" "DisplayIcon" '"$INSTDIR\Logo_128.ico"'
    WriteRegStr HKLM "${UNINSTREG}" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegDWORD HKLM "${UNINSTREG}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINSTREG}" "NoRepair" 1
    WriteUninstaller "uninstall.exe"
SectionEnd

; One of both is enough to calculate hashes
Section "hashDeep (5 hashes, uses all processor cores)" hashDeep
	SetOutPath "$INSTDIR\hashdeep"
    File progs\hashdeep\CHANGES.txt
    File progs\hashdeep\COPYING.txt
    File progs\hashdeep\FILEFORMAT.txt
    File progs\hashdeep\hashdeep.exe
    File progs\hashdeep\HASHDEEP.txt
    File progs\hashdeep\hashdeep64.exe
    File progs\hashdeep\md5deep.exe
    File progs\hashdeep\MD5DEEP.txt
    File progs\hashdeep\md5deep64.exe
    File progs\hashdeep\sha1deep.exe
    File progs\hashdeep\sha1deep64.exe
    File progs\hashdeep\sha256deep.exe
    File progs\hashdeep\sha256deep64.exe
    File progs\hashdeep\tigerdeep.exe
    File progs\hashdeep\tigerdeep64.exe
    File progs\hashdeep\whirlpooldeep.exe
    File progs\hashdeep\whirlpooldeep64.exe
SectionEnd

Section "RHash (29 hashes)" RHash
	SetOutPath "$INSTDIR\rhash"
    File progs\rhash\ChangeLog.txt
    File progs\rhash\COPYING.txt
    File progs\rhash\rhash.exe
    File progs\rhash\rhash-doc.html
SectionEnd

; Not shown in the list, asks at the end
Section "-WinMerge"
	MessageBox MB_YESNO "Install WinMerge? Filecalibur uses it to compare two collections." /SD IDYES IDNO endInstWinMerge
    ExecWait '"$INSTDIR\winmerge\${WINMERGE}"'
    Goto endInstWinMerge
    endInstWinMerge:
SectionEnd

; Remove all files
Section "Uninstall"
	; Get install directory from registry
	ReadRegStr $INSTDIR HKLM SOFTWARE\Filecalibur "Install_Dir"
	
    ; Clean Registry
    DeleteRegKey HKLM "${UNINSTREG}"
    DeleteRegKey HKLM SOFTWARE\Filecalibur
  
    ; Delete all files
	Delete "$DESKTOP\Filecalibur.lnk"
	Delete "$SMPROGRAMS\Filecalibur\Filecalibur.lnk"

    Delete "$INSTDIR\hashdeep\CHANGES.txt"
    Delete "$INSTDIR\hashdeep\COPYING.txt"
    Delete "$INSTDIR\hashdeep\FILEFORMAT.txt"
    Delete "$INSTDIR\hashdeep\hashdeep.exe"
    Delete "$INSTDIR\hashdeep\HASHDEEP.txt"
    Delete "$INSTDIR\hashdeep\hashdeep64.exe"
    Delete "$INSTDIR\hashdeep\md5deep.exe"
    Delete "$INSTDIR\hashdeep\MD5DEEP.txt"
    Delete "$INSTDIR\hashdeep\md5deep64.exe"
    Delete "$INSTDIR\hashdeep\sha1deep.exe"
    Delete "$INSTDIR\hashdeep\sha1deep64.exe"
    Delete "$INSTDIR\hashdeep\sha256deep.exe"
    Delete "$INSTDIR\hashdeep\sha256deep64.exe"
    Delete "$INSTDIR\hashdeep\tigerdeep.exe"
    Delete "$INSTDIR\hashdeep\tigerdeep64.exe"
    Delete "$INSTDIR\hashdeep\whirlpooldeep.exe"
    Delete "$INSTDIR\hashdeep\whirlpooldeep64.exe"

    Delete "$INSTDIR\rhash\ChangeLog.txt"
    Delete "$INSTDIR\rhash\COPYING.txt"
    Delete "$INSTDIR\rhash\rhash.exe"
    Delete "$INSTDIR\rhash\rhash-doc.html"

    Delete "$INSTDIR\rsync\cygwin1.dll"
    Delete "$INSTDIR\rsync\cyggcc_s-1.dll"
    Delete "$INSTDIR\rsync\cygiconv-2.dll"
    Delete "$INSTDIR\rsync\license.txt"
    Delete "$INSTDIR\rsync\NEWS.txt"
    Delete "$INSTDIR\rsync\rsync.exe"
    Delete "$INSTDIR\rsync\rsync.html"

    Delete "$INSTDIR\winmerge\WinMerge-2.14.0-Setup.exe"
    Delete "$INSTDIR\winmerge\${WINMERGE}"
	
    Delete "$INSTDIR\platforms\qminimal.dll"
    Delete "$INSTDIR\platforms\qoffscreen.dll"
    Delete "$INSTDIR\platforms\qwindows.dll"

    Delete "$INSTDIR\styles\qmodernwindowsstyle.dll"

    Delete "$INSTDIR\imageformats\qico.dll"

    Delete "$INSTDIR\icudt52.dll"
    Delete "$INSTDIR\icuin52.dll"
    Delete "$INSTDIR\icuuc52.dll"
    Delete "$INSTDIR\libgcc_s_dw2-1.dll"
    Delete "$INSTDIR\libgcc_s_seh-1.dll"
    Delete "$INSTDIR\libstdc++-6.dll"
    Delete "$INSTDIR\libwinpthread-1.dll"
    Delete "$INSTDIR\Qt5Core.dll"
    Delete "$INSTDIR\Qt5Gui.dll"
    Delete "$INSTDIR\Qt5Network.dll"
    Delete "$INSTDIR\Qt5Widgets.dll"
    Delete "$INSTDIR\Qt6Core.dll"
    Delete "$INSTDIR\Qt6Gui.dll"
    Delete "$INSTDIR\Qt6Widgets.dll"

    Delete "$INSTDIR\Filecalibur.exe"
    Delete "$INSTDIR\Logo_128.ico"
    Delete "$INSTDIR\license.txt"
    Delete "$INSTDIR\uninstall.exe"

    ; Remove Directories
	RMDir "$INSTDIR\hashdeep"
	RMDir "$INSTDIR\rhash"
	RMDir "$INSTDIR\rsync"
	RMDir "$INSTDIR\winmerge"
    RMDir "$INSTDIR\platforms"
    RMDir "$INSTDIR\styles"
    RMDir "$INSTDIR\imageformats"
    RMDir "$INSTDIR"
	RMDir "$SMPROGRAMS\Filecalibur"
	
	; Only if WinMerge is installed next to Filecalibur
	${If} ${FileExists} "$INSTDIR\..\WinMerge\unins000.exe"
		MessageBox MB_YESNO "Uninstall WinMerge?" /SD IDYES IDNO endUnInstWinMerge
		ExecWait '"$INSTDIR\..\WinMerge\unins000.exe"'
		endUnInstWinMerge:
	${EndIf}
SectionEnd
