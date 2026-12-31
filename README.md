# OpenSCADA for Windows (64-bit)

**[Українською](README.uk.md)** | English

[![Download](https://img.shields.io/github/v/release/xonders/openscada-windows-port?label=download&color=brightgreen)](https://github.com/xonders/openscada-windows-port/releases/latest)
![OpenSCADA](https://img.shields.io/badge/OpenSCADA-0.9.9--5%20LTS-009688)
![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6?logo=windows)
![Toolchain](https://img.shields.io/badge/toolchain-MSYS2%20UCRT64%20%7C%20MinGW--w64%20%7C%20Qt5-41CD52)
![Status](https://img.shields.io/badge/status-Beta%20(32%2F49%20modules)-orange)
![License](https://img.shields.io/badge/license-GPL--2.0-blue)

Unofficial native **64-bit Windows** port of **[OpenSCADA 0.9.9-5 LTS](http://oscada.org)** (latest Long-Term Support release, originally developed for Linux by Roman Savochenko), built with MSYS2 UCRT64 / MinGW-w64 GCC and Qt5.

> **Goal:** Run OpenSCADA natively on Windows without WSL, Cygwin, or MSYS2 runtime dependencies — both as a standalone portable folder and via an NSIS installer.

---

## Download & Install

- **Installer (64-bit Windows, ~47.5 MB):** [OpenSCADA-0.9.9-5-LTS-beta2-win64-setup.exe](https://github.com/xonders/openscada-windows-port/releases/download/v0.9.9-5-LTS-beta2/OpenSCADA-0.9.9-5-LTS-beta2-win64-setup.exe)
- **All releases, release notes & `SHA256SUMS.txt`:** [GitHub Releases](https://github.com/xonders/openscada-windows-port/releases/latest)

The single unified installer lets you choose one of three modes:
- **Full (all 30 modules)** — complete desktop, web, DAQ, DB, archive, `busybox-w32`, and Net-SNMP MIBs bundle.
- **Remote Client** — lightweight workstation client (`QTStarter`, `QTCfg`, `Vision`, `SQLite`, `Transport.SSL` + OpenSSL).
- **Custom** — per-module selection with automatic logical and runtime DLL dependencies.

User projects in `%USERPROFILE%\.openscada\` are preserved across upgrades and uninstall.

---

## Highlights

- **Native Windows GUI & Console binaries:**
  - `openscada.exe` — Windows GUI subsystem (no background console window).
  - `openscada_con.exe` — console subsystem for CLI flags, scripting, and debugging.
- **Native Windows Project Manager (`UI.QTStarter`):** stores projects in `%USERPROFILE%\.openscada\`, backed by SQLite, with `tar.exe` backups/restore and a read-only locale selector.
- **Full Qt5 + Web UI stack:** `QTCfg`, `Vision` (with `Qt5Svg` and `FFTW3`), `VCAEngine`, `WebCfg`, `WebCfgD`, `WebUser`, and `WebVision` (`libgd` + `FFTW3`).
- **Remote & Industrial Connectivity:** `Sockets`, `SSL` (OpenSSL 4.x / TLS 1.3), `SelfSystem`, `HTTP`, `UserProtocol`, `ModBus`, `OPC_UA` (client + server), `SNMP` (static Net-SNMP 5.9.5.2 + 64 bundled MIBs).
- **Databases & Archives:** `SQLite`, `DBF`, `DBGate`, `ODBC` (native Windows `odbc32.dll`), `PostgreSQL`, `MySQL`/`MariaDB`, `FSArch` (native zlib), `DBArch`.
- **POSIX Shell Compatibility (`Special.FLibSYS.sysCall`):** bundles `busybox-w32` (64-bit UTF-8, GPLv2) executed silently via `CREATE_NO_WINDOW`.
- **Self-Contained Portable Bundle:** all required runtime DLLs, Qt plugins, locales, icons, and MIBs are packaged locally — verified under clean `PATH = C:\Windows\System32;C:\Windows`.

---

## Porting Progress (32 / 49 Modules)

### ✅ Ported & Verified (32 modules: 2 built-in + 30 shared DLLs)

| Subsystem | Modules | Notes |
|---|---|---|
| **Built-in Core** | `Transport.Sockets`, `Protocol.SelfSystem` | Winsock2 native networking |
| **DB (6)** | `DB.SQLite`, `DB.DBF`, `DB.DBGate`, `DB.ODBC`, `DB.PostgreSQL`, `DB.MySQL` | `DB.ODBC` uses native Windows `odbc32.dll`; `DB.MySQL` uses MariaDB Connector/C |
| **Archive (2)** | `Archive.FSArch`, `Archive.DBArch` | `FSArch` uses native `zlib` compression and Win32 FS handling |
| **Transport (1)** | `Transport.SSL` | OpenSSL 4.x / TLS 1.3, Winsock2 non-blocking BIO |
| **Protocol (2)** | `Protocol.HTTP`, `Protocol.UserProtocol` | Binary-safe `O_BINARY` static file serving in `HTTP` |
| **UI (8)** | `UI.QTStarter`, `UI.QTCfg`, `UI.Vision`, `UI.VCAEngine`, `UI.WebCfg`, `UI.WebCfgD`, `UI.WebUser`, `UI.WebVision` | `Qt5Svg` enabled; `Vision` defaults to `VCAstation = *`; `WebCfgD`/`WebVision` use `libgd` |
| **DAQ (7)** | `DAQ.ModBus` *(+ `Protocol.ModBus`)*, `DAQ.LogicLev`, `DAQ.JavaLikeCalc`, `DAQ.DAQGate`, `DAQ.OPC_UA` *(+ `Protocol.OPC_UA`)*, `DAQ.SNMP`, `DAQ.System` | `SNMP` bundles static `Net-SNMP 5.9.5.2` + 64 MIBs; `DAQ.System` uses native Win32 APIs (CPU, RAM, Uptime, Drives/FS, Disk I/O, Network, Processes, Power/Battery) |
| **Special (4)** | `Special.FLibSYS`, `Special.FLibMath`, `Special.FLibComplex1`, `Special.SystemTests` | `FLibSYS` includes OpenSSL MD5, FFTW3 FFT, and silent UTF-8 `sysCall` via `busybox-w32` |

### 🟡 Planned / Roadmap

| Module | Status | Notes |
|---|---|---|
| `Transport.Serial` | Deferred | Requires Win32 COM port implementation (`CreateFile` / `DCB` / `COMMTIMEOUTS`) and physical serial hardware for testing |
| `DAQ.Siemens` | Candidate | S7 ISO-on-TCP over Winsock2 (`libnodave`); Linux-only Hilscher CIF card API excluded |
| `DAQ.BlockCalc` | Optional | Pure C++ block-scheme calculator (zero external deps); low practical priority |

### ⚪ Not Planned / Niche (Excluded from Default Scope — 8 modules)

These modules are rare in real-world Windows deployments and are excluded from the default bundle to avoid extra dependencies and maintenance overhead (contributions / PRs welcome):

- **Rare DBs:** `DB.FireBird`, `DB.LDAP`
- **Niche DAQ:** `DAQ.DCON`, `DAQ.MMS`, `DAQ.AMRDevs`, `DAQ.FT3`, `DAQ.BFN`, `DAQ.SoundCard`

### ❌ Out of Scope / Won't Port (Linux-only Hardware Drivers — 6 modules)

These modules rely on Linux kernel APIs, closed x86-32/ARM Linux binary blobs, or dedicated Linux controller firmware and **will not be ported to Windows**:

- `DAQ.Comedi` — Linux `comedilib` / `/dev/comedi*` kernel driver framework
- `DAQ.GPIO` — Linux `sysfs` / embedded board GPIO
- `DAQ.ICP_DAS` — closed Linux x86-32 / ARM static libraries (`libi8k`)
- `DAQ.DiamondBoards` — Linux x86-32 Diamond Systems driver (`libdscud`)
- `DAQ.Fastwel` — Linux x86-32 Fastwel FBUS/DIO driver
- `DAQ.SMH2Gi` — Segnetics SMH 2Gi Linux controller firmware interface

---

## Known Limitations (Beta)

- **`DAQ.System`:** Linux-only `Sensors` (`lm-sensors`/`hwmon`) and `HddSmart` (`smartctl`) are gracefully disabled on Windows; `FS` inode counts report `EVAL`.
- **`UI.QTStarter`:** launching a second `QTStarter` instance while the project is minimized to the system tray warns that the project is already running; closing the second instance leaves the tray instance running normally.
- **`DAQ.ModBus` / `DAQ.DCON`:** TCP/UDP modes work; serial RTU/ASCII requires `Transport.Serial`.

---

## Building from Source (MSYS2 UCRT64)

Open the **MSYS2 UCRT64** shell:

```bash
# 1. Install toolchain and dependencies
pacman -Syu --noconfirm
pacman -S --needed --noconfirm $(grep -v '^#' win32/deps.txt | xargs)

# 2. Build OpenSCADA (auto-builds static Net-SNMP 5.9.5.2 on first run)
./win32/build.sh

# 3. Assemble standalone portable bundle -> dist-win32/OpenSCADA-Client/
./win32/package.sh
# Or assemble the lightweight Remote Client profile (QTStarter, QTCfg, Vision, SQLite, SSL):
# PROFILE=client PKG_DIR=dist-win32/OpenSCADA-Client-Lite ./win32/package.sh

# 4. (Optional) Build unified NSIS installer (Full / Remote Client / Custom)
./win32/make_installer.sh
# -> dist-win32/OpenSCADA-0.9.9-5-LTS-beta2-win64-setup.exe
```

### Unified Windows Installer Presets

The NSIS installer (`dist-win32/OpenSCADA-*-win64-setup.exe`) provides one setup package with three installation modes:

- **Full (all 30 modules):** complete desktop + web + DAQ + DB + archive + `busybox-w32` + Net-SNMP MIBs bundle.
- **Remote Client:** lightweight workstation client with `Transport.Sockets`, `Protocol.SelfSystem`, `Transport.SSL` (OpenSSL), `DB.SQLite`, `UI.QTStarter`, `UI.QTCfg`, and `UI.Vision` (uses `oscada_start_client.xml` without `FSArch` or inbound server listeners).
- **Custom:** per-module checkboxes grouped by subsystem with automatic dependency selection (`UI.Web*` → `Protocol.HTTP`, `UI.WebVision` → `UI.VCAEngine`) and auto-managed runtime DLL sets (`OpenSSL`, `SNMP`, `PostgreSQL`, `MariaDB`, `libgd`).

See [`win32/README.md`](win32/README.md) for detailed packaging, runtime, and troubleshooting notes.

---

## Repository Structure & Upstream Rebase Workflow

```text
openscada/    OpenSCADA source tree (unversioned path for clean rebases)
data/         OpenSCADA data files, icons, and sample libraries
win32/        Windows build, packaging, Net-SNMP, NSIS scripts, and busybox.exe
```

- `upstream` branch (tagged `upstream/0.9.9`, OpenSCADA `0.9.9-5 LTS`) — pristine upstream OpenSCADA release.
- `win32-0.9.9` branch — atomic Windows adaptation commits layered cleanly on top of `upstream/0.9.9`.

To update to a newer OpenSCADA release (e.g., `0.9.10`):

```bash
git checkout upstream
# Replace openscada/ and data/ with the new release, commit, and tag upstream/0.9.10
git checkout -b win32-0.9.10 win32-0.9.9
git rebase upstream/0.9.10
```

---

## License & Acknowledgments

- **OpenSCADA** and this port are licensed under the **GNU General Public License v2.0** — see [`LICENSE`](LICENSE).
- Original OpenSCADA project: Roman Savochenko — [oscada.org](http://oscada.org).
- Bundled third-party components in binary builds: `busybox-w32` (GPLv2), Net-SNMP (BSD), Qt5 (LGPL), OpenSSL, SQLite3, PostgreSQL `libpq`, MariaDB Connector/C, `libgd`, FFTW3, zlib, PCRE2.
