# OpenSCADA 0.9.9-5 LTS — Windows Port (MSYS2 UCRT64)

## Repository Layout
- `openscada/` — OpenSCADA source tree (unversioned directory name for clean Git history across releases)
- `data/` — OpenSCADA data files and configs (`openscada-res`)
- `doc/` — Local offline documentation (ignored by Git)
- `win32/` — Windows-specific build scripts, dependency lists, and client configs
- `build-win32/` — Out-of-tree build directory (ignored by Git)
- `dist-win32/` — Staged installation output (ignored by Git)

## Branch Strategy
- `upstream` — Pristine upstream releases tagged `upstream/<version>` (e.g. `upstream/0.9.9`, currently `0.9.9-5 LTS`)
- `win32-<version>` — Windows adaptation commits rebased cleanly on top of `upstream/<version>`

## Updating to a New Upstream Release (e.g. 0.9.10)
```bash
git checkout upstream
# Replace openscada/ and data/ contents with the new release, then:
git add -A
git commit -m "Import OpenSCADA 0.9.10"
git tag upstream/0.9.10

git checkout -b win32-0.9.10 win32-0.9.9
git rebase upstream/0.9.10
```

## Installing MSYS2 UCRT64 Dependencies
From the **MSYS2 UCRT64** shell:
```bash
pacman -Syu --noconfirm
pacman -S --needed --noconfirm $(grep -v '^#' win32/deps.txt | xargs)
```

## Building (Qt Client + Web UI + HTTP + UserProtocol + DBs + Archives + SSL + VCAEngine + DAQ + Special)
From the **MSYS2 UCRT64** shell:
```bash
./win32/build.sh
```
`win32/build.sh` automatically invokes `./win32/build_netsnmp.sh` on first run to build a static `libnetsnmp.a` and standard MIB files into `build-win32/deps/netsnmp/`.

## Packaging a Standalone Portable Bundle
From the **MSYS2 UCRT64** shell (after `build.sh`):
```bash
# Full bundle (default, all 30 modules + busybox-w32 + MIBs)
./win32/package.sh

# Lightweight Remote Client bundle (QTStarter, QTCfg, Vision, SQLite, SSL)
PROFILE=client PKG_DIR=dist-win32/OpenSCADA-Client-Lite ./win32/package.sh
```
The full profile creates a self-contained folder at `dist-win32/OpenSCADA-Client/` containing:
- `openscada.exe` (Windows GUI subsystem — launches with no console window)
- `openscada_con.exe` (Windows Console subsystem — for CLI `--help` and `openscada_debug.bat`)
- `liboscada.dll` (with builtin `Transport.Sockets` and `Protocol.SelfSystem`)
- `modules/` (`arh_DBArch.dll`, `arh_FSArch.dll`, `bd_DBF.dll`, `bd_DBGate.dll`, `bd_MySQL.dll`, `bd_ODBC.dll`, `bd_PostgreSQL.dll`, `bd_SQLite.dll`, `daq_DAQGate.dll`, `daq_JavaLikeCalc.dll`, `daq_LogicLev.dll`, `daq_ModBus.dll`, `daq_OPC_UA.dll`, `daq_SNMP.dll`, `daq_System.dll`, `prot_HTTP.dll`, `prot_UserProtocol.dll`, `spec_FLibComplex1.dll`, `spec_FLibMath.dll`, `spec_FLibSYS.dll`, `spec_SystemTests.dll`, `tr_SSL.dll`, `ui_QTStarter.dll`, `ui_QTCfg.dll`, `ui_VCAEngine.dll`, `ui_Vision.dll`, `ui_WebCfg.dll`, `ui_WebCfgD.dll`, `ui_WebUser.dll`, `ui_WebVision.dll`)
- `mibs/` (standard Net-SNMP MIB `.txt` files loaded automatically by `DAQ.SNMP`)
- `busybox.exe` (busybox-w32 64-bit UTF-8, GPLv2 — provides POSIX `sh` and core Unix applets for `Special.FLibSYS.sysCall`, executed silently via `CREATE_NO_WINDOW`)
- Qt5 runtime DLLs (including `Qt5Svg.dll`), SQLite3 (`libsqlite3-0.dll`), PostgreSQL (`libpq.dll`), MariaDB/MySQL (`libmariadb.dll`), GD (`libgd.dll`), OpenSSL (`libssl-4-x64.dll`, `libcrypto-4-x64.dll`), FFTW3 (`libfftw3-3.dll`), platform/style/imageformats/iconengines/printsupport plugins, `qt.conf` (`DB.ODBC` uses Windows built-in `odbc32.dll`)
- `oscada.xml` (base config, preserved across repackages unless `OVERWRITE_CONFIG=1`), `oscada_start.xml` (SQLite project template; `PROFILE=client` installs `oscada_start_client.xml` without `FSArch` or inbound listeners), `icons/`, `locale/`
- `openscada.bat` and `openscada_debug.bat`

The folder can be copied to any 64-bit Windows machine without installing MSYS2 or Qt.

## Building the Unified Windows Installer (NSIS)
From the **MSYS2 UCRT64** shell (after `build.sh`):
```bash
./win32/make_installer.sh
```
This stages a clean full copy of the portable bundle (with the pristine default `oscada.xml`), computes exact runtime DLL dependency sets dynamically via `ldd`, and compiles a single LZMA-compressed 64-bit installer at `dist-win32/OpenSCADA-0.9.9-5-LTS-beta2-win64-setup.exe`:
- **Components page** with two presets plus automatic **Custom** mode:
  - **Full (all 30 modules):** all modules, `busybox.exe`, Net-SNMP MIBs, and full `oscada_start.xml`
  - **Remote Client:** Core + `DB.SQLite`, `UI.QTStarter`, `UI.QTCfg`, `UI.Vision`, and `Transport.SSL` (+ OpenSSL), using `oscada_start_client.xml`
  - **Custom:** per-module checkboxes grouped by subsystem with automatic dependency selection (`UI.Web*` → `Protocol.HTTP`, `UI.WebVision` → `UI.VCAEngine`) and auto-managed runtime DLL sets (`OpenSSL`, `SNMP`, `PostgreSQL`, `MariaDB`, `libgd`)
- Installs to `C:\Program Files\OpenSCADA` with Start Menu and Desktop shortcuts and embedded OpenSCADA icon
- Cleans stale binaries/modules/MIBs/DLLs on reinstall so switching between Full, Client, and Custom leaves no orphans
- Displays GPLv2 license and auto-selects Ukrainian or English wizard UI
- On uninstall, removes only program files (including `mibs/`) and keeps user projects in `%USERPROFILE%\.openscada\` untouched
- Customize version tag via `RELEASE_SUFFIX="" ./win32/make_installer.sh` (outputs `OpenSCADA-0.9.9-5-LTS-win64-setup.exe`), or override `UPSTREAM_REV`, `LTS_TAG`, `APP_VERSION`, or `APP_FILE_VERSION`

## Running, Projects, & Remote OpenSCADA Stations
1. **Project Manager mode (default):** launch `openscada.exe` (or `openscada.bat`) without `--config`. **QTStarter** opens the Projects Manager showing projects in `%USERPROFILE%\.openscada\` (override with `--projUserDir=<dir>`):
   - Click **Create/update project** to create a new SQLite-backed project (`oscada.xml` + `St.db`).
   - Double-click a project (or pass `--projName=<Name>`) to launch or switch projects seamlessly.
   - Right-click a project for **BackUp**, **Restore**, or **Remove** (backups use Windows built-in `tar.exe`).
2. **Direct custom-config mode:** launch `openscada.exe --config=oscada.xml` to bypass the project list and use a single config file directly.
3. **Debug console logs:** launch `openscada_debug.bat` (or `openscada_con.exe --help`).
4. **Remote stations:** inside any project's **QTCfg** -> **Transports** -> **External hosts**, add remote OpenSCADA stations (`Transport = Sockets`, `Address = TCP:<ip>:10005`, user/password) and click **Save** (stored in the project's `St.db` SQLite database).
5. **Vision:** by default on Windows (`VCAstation = *`), **Vision** prompts to select either the `<Local>` station (`UI.VCAEngine`) or a remote VCA station and user.
6. **UI language:** follows the Windows user locale automatically (UTF-8); set `<prm id="Lang">uk_UA.UTF-8</prm>` or `en_US.UTF-8` (or pass `--lang=...`) to override.
