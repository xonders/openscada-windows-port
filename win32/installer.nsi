; Minimal NSIS installer script for OpenSCADA Windows (64-bit)
; Build via: win32/make_installer.sh

Unicode True
!include "MUI2.nsh"

!ifndef APP_NAME
  !define APP_NAME "OpenSCADA"
!endif
!ifndef APP_VERSION
  !define APP_VERSION "0.9.9-beta1"
!endif
!ifndef APP_PUBLISHER
  !define APP_PUBLISHER "OpenSCADA Project"
!endif
!ifndef APP_URL
  !define APP_URL "https://oscada.org"
!endif
!ifndef PKG_DIR
  !define PKG_DIR "..\dist-win32\OpenSCADA-Client"
!endif
!ifndef WIN32_DIR
  !define WIN32_DIR "."
!endif
!ifndef LICENSE_FILE
  !define LICENSE_FILE "..\openscada\COPYING"
!endif
!ifndef OUT_FILE
  !define OUT_FILE "..\dist-win32\OpenSCADA-${APP_VERSION}-win64-setup.exe"
!endif
!ifndef INST_SIZE_KB
  !define INST_SIZE_KB 84000
!endif

!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}"
!define SM_FOLDER  "$SMPROGRAMS\${APP_NAME}"

Name "${APP_NAME} ${APP_VERSION}"
OutFile "${OUT_FILE}"
InstallDir "$PROGRAMFILES64\${APP_NAME}"
InstallDirRegKey HKLM "${UNINST_KEY}" "InstallLocation"
RequestExecutionLevel admin
SetCompressor /SOLID lzma
ShowInstDetails show
ShowUninstDetails show

; Modern UI configuration
!define MUI_ABORTWARNING
!define MUI_ICON "${WIN32_DIR}\openscada.ico"
!define MUI_UNICON "${WIN32_DIR}\openscada.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\openscada.exe"

; Minimal installer pages
!insertmacro MUI_PAGE_LICENSE "${LICENSE_FILE}"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

; Minimal uninstaller pages
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

; Auto-selected UI languages (matches Windows OS language)
!insertmacro MUI_LANGUAGE "Ukrainian"
!insertmacro MUI_LANGUAGE "English"

Function .onInit
    SetRegView 64
    SetShellVarContext all
FunctionEnd

Function un.onInit
    SetRegView 64
    SetShellVarContext all
FunctionEnd

Section "Install"
    SetOutPath "$INSTDIR"

    ; Copy portable OpenSCADA client files
    File /r "${PKG_DIR}\*.*"

    ; Create Start Menu shortcuts
    CreateDirectory "${SM_FOLDER}"
    CreateShortcut "${SM_FOLDER}\${APP_NAME}.lnk" "$INSTDIR\openscada.exe" "" "$INSTDIR\openscada.exe" 0
    CreateShortcut "${SM_FOLDER}\${APP_NAME} (Debug Console).lnk" "$INSTDIR\openscada_debug.bat" "" "$INSTDIR\openscada.exe" 0
    CreateShortcut "${SM_FOLDER}\Uninstall ${APP_NAME}.lnk" "$INSTDIR\Uninstall.exe"

    ; Create Desktop shortcut
    CreateShortcut "$DESKTOP\${APP_NAME}.lnk" "$INSTDIR\openscada.exe" "" "$INSTDIR\openscada.exe" 0

    ; Write uninstaller and Add/Remove Programs registry entries
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    WriteRegStr HKLM "${UNINST_KEY}" "DisplayName" "${APP_NAME} ${APP_VERSION}"
    WriteRegStr HKLM "${UNINST_KEY}" "DisplayVersion" "${APP_VERSION}"
    WriteRegStr HKLM "${UNINST_KEY}" "Publisher" "${APP_PUBLISHER}"
    WriteRegStr HKLM "${UNINST_KEY}" "URLInfoAbout" "${APP_URL}"
    WriteRegStr HKLM "${UNINST_KEY}" "DisplayIcon" "$INSTDIR\openscada.exe,0"
    WriteRegStr HKLM "${UNINST_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${UNINST_KEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegStr HKLM "${UNINST_KEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
    WriteRegDWORD HKLM "${UNINST_KEY}" "EstimatedSize" ${INST_SIZE_KB}
    WriteRegDWORD HKLM "${UNINST_KEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNINST_KEY}" "NoRepair" 1
SectionEnd

Section "Uninstall"
    ; Remove shortcuts
    Delete "${SM_FOLDER}\${APP_NAME}.lnk"
    Delete "${SM_FOLDER}\${APP_NAME} (Debug Console).lnk"
    Delete "${SM_FOLDER}\Uninstall ${APP_NAME}.lnk"
    RMDir "${SM_FOLDER}"
    Delete "$DESKTOP\${APP_NAME}.lnk"

    ; Remove installed program files ONLY.
    ; User projects in %USERPROFILE%\.openscada are intentionally kept untouched.
    RMDir /r "$INSTDIR\icons"
    RMDir /r "$INSTDIR\iconengines"
    RMDir /r "$INSTDIR\imageformats"
    RMDir /r "$INSTDIR\locale"
    RMDir /r "$INSTDIR\modules"
    RMDir /r "$INSTDIR\platforms"
    RMDir /r "$INSTDIR\printsupport"
    RMDir /r "$INSTDIR\styles"
    Delete "$INSTDIR\*.dll"
    Delete "$INSTDIR\*.exe"
    Delete "$INSTDIR\*.bat"
    Delete "$INSTDIR\oscada.xml"
    Delete "$INSTDIR\oscada_start.xml"
    Delete "$INSTDIR\qt.conf"
    RMDir "$INSTDIR"

    ; Remove Add/Remove Programs entry
    DeleteRegKey HKLM "${UNINST_KEY}"
SectionEnd
