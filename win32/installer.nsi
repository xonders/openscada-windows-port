; Unified NSIS installer script for OpenSCADA Windows (64-bit)
; Supports Full, Remote Client (with SSL), and Custom per-module selection.
; Build via: win32/make_installer.sh

Unicode True
!include "MUI2.nsh"
!include "Sections.nsh"
!include "LogicLib.nsh"

!ifndef APP_NAME
  !define APP_NAME "OpenSCADA"
!endif
!ifndef APP_VERSION
  !define APP_VERSION "0.9.9-5 LTS (beta2)"
!endif
!ifndef VI_PRODUCT_VERSION
  !define VI_PRODUCT_VERSION "0.9.9.5"
!endif
!ifndef APP_DISPLAY_NAME
  !define APP_DISPLAY_NAME "${APP_NAME} ${APP_VERSION}"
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
  !define OUT_FILE "..\dist-win32\OpenSCADA-0.9.9-5-LTS-beta2-win64-setup.exe"
!endif
!ifndef INST_SIZE_KB
  !define INST_SIZE_KB 178000
!endif
!ifndef DEPS_NSH
  !define DEPS_NSH "${PKG_DIR}\generated_deps.nsh"
!endif
!ifndef CLIENT_START_XML
  !define CLIENT_START_XML "${WIN32_DIR}\oscada_start_client.xml"
!endif

!include "${DEPS_NSH}"

!define UNINST_KEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP_NAME}"
!define SM_FOLDER  "$SMPROGRAMS\${APP_NAME}"

Name "${APP_DISPLAY_NAME}"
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

; Installer pages
!insertmacro MUI_PAGE_LICENSE "${LICENSE_FILE}"
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

; Uninstaller pages
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

; Auto-selected UI languages (matches Windows OS language)
!insertmacro MUI_LANGUAGE "Ukrainian"
!insertmacro MUI_LANGUAGE "English"

; Windows PE version metadata for the installer executable
VIProductVersion "${VI_PRODUCT_VERSION}"
VIFileVersion "${VI_PRODUCT_VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductName" "${APP_NAME}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductVersion" "${APP_VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileDescription" "${APP_DISPLAY_NAME} Setup"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileVersion" "${APP_VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "CompanyName" "${APP_PUBLISHER}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "LegalCopyright" "Copyright (C) 2003-2026 Roman Savochenko (GPLv2)"

; Messages
LangString MSG_ALREADY_INSTALLED ${LANG_ENGLISH} \
    "An existing installation was detected:$\r$\n$\r$\n  $0$\r$\n  ($1)$\r$\n$\r$\nDo you want to overwrite it with ${APP_DISPLAY_NAME}?$\r$\nClick 'Yes' to continue or 'No' to cancel."
LangString MSG_ALREADY_INSTALLED ${LANG_UKRAINIAN} \
    "Виявлено вже встановлену версію:$\r$\n$\r$\n  $0$\r$\n  ($1)$\r$\n$\r$\nПерезаписати її версією ${APP_DISPLAY_NAME}?$\r$\nНатисніть «Так» для продовження або «Ні» для скасування."

; Install presets (NSIS adds "Custom" automatically)
LangString INSTTYPE_FULL ${LANG_ENGLISH} "Full (all 30 modules)"
LangString INSTTYPE_FULL ${LANG_UKRAINIAN} "Повна версія (усі 30 модулів)"
LangString INSTTYPE_CLIENT ${LANG_ENGLISH} "Remote Client (QTStarter, QTCfg, Vision, SQLite, SSL)"
LangString INSTTYPE_CLIENT ${LANG_UKRAINIAN} "Клієнт віддалених станцій (QTStarter, QTCfg, Vision, SQLite, SSL)"

InstType "$(INSTTYPE_FULL)"   ; 1
InstType "$(INSTTYPE_CLIENT)" ; 2

; Group and section display names
LangString SEC_CORE_NAME ${LANG_ENGLISH} "Core + Qt Client (required)"
LangString SEC_CORE_NAME ${LANG_UKRAINIAN} "Ядро + Qt-клієнт (обов'язково)"
LangString GRP_TRANS_NAME ${LANG_ENGLISH} "Transports & Protocols"
LangString GRP_TRANS_NAME ${LANG_UKRAINIAN} "Транспорти та протоколи"
LangString GRP_UI_NAME ${LANG_ENGLISH} "User Interface (UI)"
LangString GRP_UI_NAME ${LANG_UKRAINIAN} "Інтерфейси користувача (UI)"
LangString GRP_DAQ_NAME ${LANG_ENGLISH} "Data Acquisition (DAQ)"
LangString GRP_DAQ_NAME ${LANG_UKRAINIAN} "Збір даних (DAQ)"
LangString GRP_DB_NAME ${LANG_ENGLISH} "Databases (DB)"
LangString GRP_DB_NAME ${LANG_UKRAINIAN} "Бази даних (DB)"
LangString GRP_ARCH_NAME ${LANG_ENGLISH} "Archives"
LangString GRP_ARCH_NAME ${LANG_UKRAINIAN} "Архіви"
LangString GRP_SPEC_NAME ${LANG_ENGLISH} "Special"
LangString GRP_SPEC_NAME ${LANG_UKRAINIAN} "Спеціальні"

; ---------------------------------------------------------------------------
; Core section (always installed, cleans stale files from previous installs)
; ---------------------------------------------------------------------------
Section "$(SEC_CORE_NAME)" SEC_CORE
    SectionIn 1 2 RO

    ; Remove stale binaries/modules/MIBs when switching Full <-> Client <-> Custom.
    ; User projects in %USERPROFILE%\.openscada are intentionally untouched.
    RMDir /r "$INSTDIR\modules"
    RMDir /r "$INSTDIR\mibs"
    RMDir /r "$INSTDIR\locale"
    Delete "$INSTDIR\*.dll"
    Delete "$INSTDIR\busybox.exe"
    Delete "$INSTDIR\BUILD_INFO.txt"

    SetOutPath "$INSTDIR"

    ; Core executables and launchers
    File "${PKG_DIR}\openscada.exe"
    File "${PKG_DIR}\openscada_con.exe"
    File "${PKG_DIR}\openscada.bat"
    File "${PKG_DIR}\openscada_debug.bat"
    File "${PKG_DIR}\oscada.xml"
    File "${PKG_DIR}\qt.conf"

    ; Default lightweight client project template (overwritten if Archive.FSArch is installed)
    File "/oname=oscada_start.xml" "${CLIENT_START_XML}"

    ; Base runtime DLLs (liboscada, Qt5, SQLite, FFTW3, ICU, etc.)
    !insertmacro INST_BASE_DLLS

    ; Extra staged files (if EXTRA_STAGE_DIR was provided)
    !insertmacro INST_EXTRA_FILES

    ; Core Qt5 plugins, icons, and localizations
    SetOutPath "$INSTDIR\platforms"
    File /r "${PKG_DIR}\platforms\*.*"
    SetOutPath "$INSTDIR\styles"
    File /r "${PKG_DIR}\styles\*.*"
    SetOutPath "$INSTDIR\imageformats"
    File /r "${PKG_DIR}\imageformats\*.*"
    SetOutPath "$INSTDIR\iconengines"
    File /r "${PKG_DIR}\iconengines\*.*"
    SetOutPath "$INSTDIR\printsupport"
    File /r "${PKG_DIR}\printsupport\*.*"
    SetOutPath "$INSTDIR\icons"
    File /r "${PKG_DIR}\icons\*.*"
    SetOutPath "$INSTDIR\locale"
    File /r "${PKG_DIR}\locale\*.*"

    ; Core client modules
    SetOutPath "$INSTDIR\modules"
    File "${PKG_DIR}\modules\bd_SQLite.dll"
    File "${PKG_DIR}\modules\ui_QTStarter.dll"
    File "${PKG_DIR}\modules\ui_QTCfg.dll"
    File "${PKG_DIR}\modules\ui_Vision.dll"

    SetOutPath "$INSTDIR"

    ; Start Menu shortcuts
    CreateDirectory "${SM_FOLDER}"
    CreateShortcut "${SM_FOLDER}\${APP_NAME}.lnk" "$INSTDIR\openscada.exe" "" "$INSTDIR\openscada.exe" 0
    CreateShortcut "${SM_FOLDER}\${APP_NAME} (Debug Console).lnk" "$INSTDIR\openscada_debug.bat" "" "$INSTDIR\openscada.exe" 0
    CreateShortcut "${SM_FOLDER}\Uninstall ${APP_NAME}.lnk" "$INSTDIR\Uninstall.exe"

    ; Desktop shortcut
    CreateShortcut "$DESKTOP\${APP_NAME}.lnk" "$INSTDIR\openscada.exe" "" "$INSTDIR\openscada.exe" 0

    ; Uninstaller and Add/Remove Programs registry entries
    WriteUninstaller "$INSTDIR\Uninstall.exe"
    WriteRegStr HKLM "${UNINST_KEY}" "DisplayName" "${APP_DISPLAY_NAME}"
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

; ---------------------------------------------------------------------------
; Transports & Protocols
; ---------------------------------------------------------------------------
SectionGroup "$(GRP_TRANS_NAME)" GRP_TRANS
    Section "Transport.SSL" SEC_SSL
        SectionIn 1 2
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\tr_SSL.dll"
    SectionEnd

    Section "Protocol.HTTP" SEC_HTTP
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\prot_HTTP.dll"
    SectionEnd

    Section "Protocol.UserProtocol" SEC_USERPROT
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\prot_UserProtocol.dll"
    SectionEnd
SectionGroupEnd

; ---------------------------------------------------------------------------
; User Interface (UI)
; ---------------------------------------------------------------------------
SectionGroup "$(GRP_UI_NAME)" GRP_UI
    Section "UI.VCAEngine" SEC_VCAENGINE
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\ui_VCAEngine.dll"
    SectionEnd

    Section "UI.WebCfg" SEC_WEBCFG
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\ui_WebCfg.dll"
    SectionEnd

    Section "UI.WebCfgD" SEC_WEBCFGD
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\ui_WebCfgD.dll"
    SectionEnd

    Section "UI.WebUser" SEC_WEBUSER
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\ui_WebUser.dll"
    SectionEnd

    Section "UI.WebVision" SEC_WEBVISION
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\ui_WebVision.dll"
    SectionEnd
SectionGroupEnd

; ---------------------------------------------------------------------------
; Data Acquisition (DAQ)
; ---------------------------------------------------------------------------
SectionGroup "$(GRP_DAQ_NAME)" GRP_DAQ
    Section "DAQ.ModBus" SEC_MODBUS
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\daq_ModBus.dll"
    SectionEnd

    Section "DAQ.OPC_UA" SEC_OPCUA
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\daq_OPC_UA.dll"
    SectionEnd

    Section "DAQ.SNMP (+ MIBs)" SEC_SNMP
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\daq_SNMP.dll"
        SetOutPath "$INSTDIR\mibs"
        File /nonfatal "${PKG_DIR}\mibs\*.txt"
    SectionEnd

    Section "DAQ.System" SEC_SYSTEM
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\daq_System.dll"
    SectionEnd

    Section "DAQ.LogicLev" SEC_LOGICLEV
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\daq_LogicLev.dll"
    SectionEnd

    Section "DAQ.JavaLikeCalc" SEC_JAVALIKECALC
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\daq_JavaLikeCalc.dll"
    SectionEnd

    Section "DAQ.DAQGate" SEC_DAQGATE
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\daq_DAQGate.dll"
    SectionEnd
SectionGroupEnd

; ---------------------------------------------------------------------------
; Databases (DB)
; ---------------------------------------------------------------------------
SectionGroup "$(GRP_DB_NAME)" GRP_DB
    Section "DB.DBF" SEC_DBF
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\bd_DBF.dll"
    SectionEnd

    Section "DB.DBGate" SEC_DBGATE
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\bd_DBGate.dll"
    SectionEnd

    Section "DB.ODBC" SEC_ODBC
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\bd_ODBC.dll"
    SectionEnd

    Section "DB.PostgreSQL" SEC_PG
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\bd_PostgreSQL.dll"
    SectionEnd

    Section "DB.MySQL / MariaDB" SEC_MYSQL
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\bd_MySQL.dll"
    SectionEnd
SectionGroupEnd

; ---------------------------------------------------------------------------
; Archives
; ---------------------------------------------------------------------------
SectionGroup "$(GRP_ARCH_NAME)" GRP_ARCH
    Section "Archive.FSArch" SEC_FSARCH
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\arh_FSArch.dll"
        ; Upgrade default project template to full server/archive config
        SetOutPath "$INSTDIR"
        File "/oname=oscada_start.xml" "${PKG_DIR}\oscada_start.xml"
    SectionEnd

    Section "Archive.DBArch" SEC_DBARCH
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\arh_DBArch.dll"
    SectionEnd
SectionGroupEnd

; ---------------------------------------------------------------------------
; Special
; ---------------------------------------------------------------------------
SectionGroup "$(GRP_SPEC_NAME)" GRP_SPEC
    Section "Special.FLibSYS (+ busybox-w32)" SEC_FLIBSYS
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\spec_FLibSYS.dll"
        SetOutPath "$INSTDIR"
        File /nonfatal "${PKG_DIR}\busybox.exe"
    SectionEnd

    Section "Special.FLibMath" SEC_FLIBMATH
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\spec_FLibMath.dll"
    SectionEnd

    Section "Special.FLibComplex1" SEC_FLIBCOMPLEX1
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\spec_FLibComplex1.dll"
    SectionEnd

    Section "Special.SystemTests" SEC_SYSTEMTESTS
        SectionIn 1
        SetOutPath "$INSTDIR\modules"
        File "${PKG_DIR}\modules\spec_SystemTests.dll"
    SectionEnd
SectionGroupEnd

; ---------------------------------------------------------------------------
; Hidden auto-managed runtime DLL sections
; ---------------------------------------------------------------------------
Section "-OpenSSL Runtime" SEC_RT_OPENSSL
    SectionIn 1 2
    !insertmacro INST_OPENSSL_DLLS
SectionEnd

Section "-SNMP Runtime" SEC_RT_SNMP
    SectionIn 1
    !insertmacro INST_SNMP_DLLS
SectionEnd

Section "-PostgreSQL Runtime" SEC_RT_PG
    SectionIn 1
    !insertmacro INST_PG_DLLS
SectionEnd

Section "-MariaDB Runtime" SEC_RT_MARIADB
    SectionIn 1
    !insertmacro INST_MARIADB_DLLS
SectionEnd

Section "-libgd Runtime" SEC_RT_GD
    SectionIn 1
    !insertmacro INST_GD_DLLS
SectionEnd

; ---------------------------------------------------------------------------
; Dependency synchronization
; ---------------------------------------------------------------------------
Function SyncDependencies
    ; UI.WebVision requires UI.VCAEngine and Protocol.HTTP
    ${If} ${SectionIsSelected} ${SEC_WEBVISION}
        !insertmacro SelectSection ${SEC_VCAENGINE}
        !insertmacro SelectSection ${SEC_HTTP}
    ${EndIf}

    ; UI.WebCfg / WebCfgD / WebUser require Protocol.HTTP
    ${If} ${SectionIsSelected} ${SEC_WEBCFG}
    ${OrIf} ${SectionIsSelected} ${SEC_WEBCFGD}
    ${OrIf} ${SectionIsSelected} ${SEC_WEBUSER}
        !insertmacro SelectSection ${SEC_HTTP}
    ${EndIf}

    ; OpenSSL runtime DLLs required by SSL, OPC_UA, SNMP, FLibSYS, PostgreSQL, MySQL
    ${If} ${SectionIsSelected} ${SEC_SSL}
    ${OrIf} ${SectionIsSelected} ${SEC_OPCUA}
    ${OrIf} ${SectionIsSelected} ${SEC_SNMP}
    ${OrIf} ${SectionIsSelected} ${SEC_FLIBSYS}
    ${OrIf} ${SectionIsSelected} ${SEC_PG}
    ${OrIf} ${SectionIsSelected} ${SEC_MYSQL}
        !insertmacro SelectSection ${SEC_RT_OPENSSL}
    ${Else}
        !insertmacro UnselectSection ${SEC_RT_OPENSSL}
    ${EndIf}

    ; SNMP runtime DLLs
    ${If} ${SectionIsSelected} ${SEC_SNMP}
        !insertmacro SelectSection ${SEC_RT_SNMP}
    ${Else}
        !insertmacro UnselectSection ${SEC_RT_SNMP}
    ${EndIf}

    ; PostgreSQL runtime DLLs
    ${If} ${SectionIsSelected} ${SEC_PG}
        !insertmacro SelectSection ${SEC_RT_PG}
    ${Else}
        !insertmacro UnselectSection ${SEC_RT_PG}
    ${EndIf}

    ; MariaDB runtime DLLs
    ${If} ${SectionIsSelected} ${SEC_MYSQL}
        !insertmacro SelectSection ${SEC_RT_MARIADB}
    ${Else}
        !insertmacro UnselectSection ${SEC_RT_MARIADB}
    ${EndIf}

    ; libgd runtime DLLs (used by WebCfgD and WebVision)
    ${If} ${SectionIsSelected} ${SEC_WEBCFGD}
    ${OrIf} ${SectionIsSelected} ${SEC_WEBVISION}
        !insertmacro SelectSection ${SEC_RT_GD}
    ${Else}
        !insertmacro UnselectSection ${SEC_RT_GD}
    ${EndIf}
FunctionEnd

Function .onInit
    SetRegView 64
    SetShellVarContext all

    ReadRegStr $0 HKLM "${UNINST_KEY}" "DisplayName"
    StrCmp $0 "" 0 found_existing
    ReadRegStr $0 HKLM "${UNINST_KEY}" "DisplayVersion"
    StrCmp $0 "" done_existing_check
found_existing:
    ReadRegStr $1 HKLM "${UNINST_KEY}" "InstallLocation"
    StrCmp $1 "" 0 use_existing_dir
    StrCpy $1 "$INSTDIR"
    Goto prompt_existing
use_existing_dir:
    StrCpy $INSTDIR "$1"
prompt_existing:
    MessageBox MB_YESNO|MB_ICONQUESTION "$(MSG_ALREADY_INSTALLED)" /SD IDYES IDYES done_existing_check
    Abort
done_existing_check:

    Call SyncDependencies
FunctionEnd

Function .onSelChange
    Call SyncDependencies
FunctionEnd

Function un.onInit
    SetRegView 64
    SetShellVarContext all
FunctionEnd

; ---------------------------------------------------------------------------
; Bilingual component descriptions
; ---------------------------------------------------------------------------
LangString DESC_CORE ${LANG_ENGLISH} "OpenSCADA core (built-in Sockets & SelfSystem), Qt5 runtime with SVG & FFTW3, SQLite, QTStarter, QTCfg, and Vision."
LangString DESC_CORE ${LANG_UKRAINIAN} "Ядро OpenSCADA (вбудовані Sockets і SelfSystem), Qt5 із SVG та FFTW3, SQLite, QTStarter, QTCfg і Vision."
LangString DESC_SSL ${LANG_ENGLISH} "TLS/SSL transport (OpenSSL). Included in Remote Client and Full presets."
LangString DESC_SSL ${LANG_UKRAINIAN} "Транспорт TLS/SSL (OpenSSL). Входить у повну версію та клієнт."
LangString DESC_HTTP ${LANG_ENGLISH} "HTTP/HTTPS protocol module (required by Web UI modules)."
LangString DESC_HTTP ${LANG_UKRAINIAN} "Протокол HTTP/HTTPS (потрібен для Web UI модулів)."
LangString DESC_USERPROT ${LANG_ENGLISH} "User-defined programmable protocol module."
LangString DESC_USERPROT ${LANG_UKRAINIAN} "Модуль користувацьких програмованих протоколів."
LangString DESC_VCAENGINE ${LANG_ENGLISH} "Visual Control Area (VCA) engine for local visualization projects."
LangString DESC_VCAENGINE ${LANG_UKRAINIAN} "Рушій візуальних проєктів (VCA) для локального виконання."
LangString DESC_WEBCFG ${LANG_ENGLISH} "Web-based configurator (auto-selects Protocol.HTTP)."
LangString DESC_WEBCFG ${LANG_UKRAINIAN} "Веб-конфігуратор (автоматично обирає Protocol.HTTP)."
LangString DESC_WEBCFGD ${LANG_ENGLISH} "Dynamic AJAX web configurator with libgd charts (auto-selects Protocol.HTTP)."
LangString DESC_WEBCFGD ${LANG_UKRAINIAN} "Динамічний веб-конфігуратор із графіками libgd (обирає Protocol.HTTP)."
LangString DESC_WEBUSER ${LANG_ENGLISH} "Programmable web user interface (auto-selects Protocol.HTTP)."
LangString DESC_WEBUSER ${LANG_UKRAINIAN} "Програмований веб-інтерфейс користувача (обирає Protocol.HTTP)."
LangString DESC_WEBVISION ${LANG_ENGLISH} "Web visualization runtime (auto-selects UI.VCAEngine, Protocol.HTTP, and libgd)."
LangString DESC_WEBVISION ${LANG_UKRAINIAN} "Веб-візуалізація VCA (обирає UI.VCAEngine, Protocol.HTTP і libgd)."
LangString DESC_MODBUS ${LANG_ENGLISH} "ModBus TCP/UDP data acquisition and protocol module."
LangString DESC_MODBUS ${LANG_UKRAINIAN} "Модуль збору даних і протоколу ModBus TCP/UDP."
LangString DESC_OPCUA ${LANG_ENGLISH} "OPC UA client and server data acquisition module."
LangString DESC_OPCUA ${LANG_UKRAINIAN} "Клієнт і сервер промислового протоколу OPC UA."
LangString DESC_SNMP ${LANG_ENGLISH} "SNMP client (static Net-SNMP + 64 bundled MIB files)."
LangString DESC_SNMP ${LANG_UKRAINIAN} "SNMP-клієнт (статичний Net-SNMP + 64 стандартні MIB-файли)."
LangString DESC_SYSTEM ${LANG_ENGLISH} "Native Win32 system monitoring (CPU, RAM, Disk, Network, Processes, Power)."
LangString DESC_SYSTEM ${LANG_UKRAINIAN} "Системний моніторинг Windows (CPU, RAM, диски, мережа, процеси, живлення)."
LangString DESC_LOGICLEV ${LANG_ENGLISH} "Logical level parameters and templates."
LangString DESC_LOGICLEV ${LANG_UKRAINIAN} "Логічний рівень параметрів і шаблонів."
LangString DESC_JAVALIKECALC ${LANG_ENGLISH} "Java-like scripting and calculation engine."
LangString DESC_JAVALIKECALC ${LANG_UKRAINIAN} "Рушій обчислень Java-подібного коду."
LangString DESC_DAQGATE ${LANG_ENGLISH} "Remote station data acquisition gateway."
LangString DESC_DAQGATE ${LANG_UKRAINIAN} "Шлюз збору даних із віддалених станцій."
LangString DESC_DBF ${LANG_ENGLISH} "xBase/DBF database engine."
LangString DESC_DBF ${LANG_UKRAINIAN} "Підтримка баз даних xBase/DBF."
LangString DESC_DBGATE ${LANG_ENGLISH} "Remote database gateway over SelfSystem."
LangString DESC_DBGATE ${LANG_UKRAINIAN} "Шлюз доступу до віддалених БД."
LangString DESC_ODBC ${LANG_ENGLISH} "ODBC database connector (uses native Windows odbc32.dll)."
LangString DESC_ODBC ${LANG_UKRAINIAN} "Конектор баз даних ODBC (системна odbc32.dll)."
LangString DESC_PG ${LANG_ENGLISH} "PostgreSQL database connector (libpq)."
LangString DESC_PG ${LANG_UKRAINIAN} "Конектор баз даних PostgreSQL (libpq)."
LangString DESC_MYSQL ${LANG_ENGLISH} "MySQL / MariaDB database connector (libmariadb)."
LangString DESC_MYSQL ${LANG_UKRAINIAN} "Конектор баз даних MySQL / MariaDB (libmariadb)."
LangString DESC_FSARCH ${LANG_ENGLISH} "File-system message and value archiver (zlib). Installs full project template."
LangString DESC_FSARCH ${LANG_UKRAINIAN} "Файловий архіватор повідомлень і значень (zlib). Встановлює повний шаблон проєкту."
LangString DESC_DBARCH ${LANG_ENGLISH} "Database-backed message and value archiver."
LangString DESC_DBARCH ${LANG_UKRAINIAN} "Архіватор повідомлень і значень у БД."
LangString DESC_FLIBSYS ${LANG_ENGLISH} "System API library (MD5, FFT, silent UTF-8 sysCall via bundled busybox-w32)."
LangString DESC_FLIBSYS ${LANG_UKRAINIAN} "Системна бібліотека (MD5, FFT, тихий UTF-8 sysCall через busybox-w32)."
LangString DESC_FLIBMATH ${LANG_ENGLISH} "Standard math functions library."
LangString DESC_FLIBMATH ${LANG_UKRAINIAN} "Бібліотека стандартних математичних функцій."
LangString DESC_FLIBCOMPLEX1 ${LANG_ENGLISH} "Complex signal and automation functions library."
LangString DESC_FLIBCOMPLEX1 ${LANG_UKRAINIAN} "Бібліотека функцій обробки сигналів та автоматики."
LangString DESC_SYSTEMTESTS ${LANG_ENGLISH} "Built-in OpenSCADA system tests module."
LangString DESC_SYSTEMTESTS ${LANG_UKRAINIAN} "Вбудований модуль системних тестів OpenSCADA."

!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_CORE} $(DESC_CORE)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_SSL} $(DESC_SSL)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_HTTP} $(DESC_HTTP)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_USERPROT} $(DESC_USERPROT)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_VCAENGINE} $(DESC_VCAENGINE)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_WEBCFG} $(DESC_WEBCFG)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_WEBCFGD} $(DESC_WEBCFGD)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_WEBUSER} $(DESC_WEBUSER)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_WEBVISION} $(DESC_WEBVISION)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_MODBUS} $(DESC_MODBUS)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_OPCUA} $(DESC_OPCUA)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_SNMP} $(DESC_SNMP)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_SYSTEM} $(DESC_SYSTEM)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_LOGICLEV} $(DESC_LOGICLEV)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_JAVALIKECALC} $(DESC_JAVALIKECALC)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_DAQGATE} $(DESC_DAQGATE)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_DBF} $(DESC_DBF)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_DBGATE} $(DESC_DBGATE)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_ODBC} $(DESC_ODBC)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_PG} $(DESC_PG)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_MYSQL} $(DESC_MYSQL)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_FSARCH} $(DESC_FSARCH)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_DBARCH} $(DESC_DBARCH)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_FLIBSYS} $(DESC_FLIBSYS)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_FLIBMATH} $(DESC_FLIBMATH)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_FLIBCOMPLEX1} $(DESC_FLIBCOMPLEX1)
    !insertmacro MUI_DESCRIPTION_TEXT ${SEC_SYSTEMTESTS} $(DESC_SYSTEMTESTS)
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; ---------------------------------------------------------------------------
; Uninstaller
; ---------------------------------------------------------------------------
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
    RMDir /r "$INSTDIR\mibs"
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
    Delete "$INSTDIR\BUILD_INFO.txt"
    RMDir "$INSTDIR"

    ; Remove Add/Remove Programs entry
    DeleteRegKey HKLM "${UNINST_KEY}"
SectionEnd
