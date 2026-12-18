# OpenSCADA Windows Port (MSYS2 UCRT64)

## Repository Layout
- `openscada/` — OpenSCADA source tree (unversioned directory name for clean Git history across releases)
- `data/` — OpenSCADA data files and configs (`openscada-res`)
- `doc/` — Local offline documentation (ignored by Git)
- `win32/` — Windows-specific build scripts, dependency lists, and client configs
- `build-win32/` — Out-of-tree build directory (ignored by Git)
- `dist-win32/` — Staged installation output (ignored by Git)

## Branch Strategy
- `upstream` — Pristine upstream releases tagged `upstream/<version>` (e.g. `upstream/0.9.9`)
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

## Building (Stage 1: Remote Qt Client)
From the **MSYS2 UCRT64** shell:
```bash
./win32/build.sh
```

## Packaging a Standalone Portable Bundle
From the **MSYS2 UCRT64** shell (after `build.sh`):
```bash
./win32/package.sh
```
This creates a self-contained folder at `dist-win32/OpenSCADA-Client/` (~80 MB) containing:
- `openscada.exe` (Windows GUI subsystem — launches with no console window)
- `openscada_con.exe` (Windows Console subsystem — for CLI `--help` and `openscada_debug.bat`)
- `liboscada.dll` (with builtin `Transport.Sockets` and `Protocol.SelfSystem`)
- `modules/` (`ui_QTStarter.dll`, `ui_QTCfg.dll`, `ui_Vision.dll`)
- Qt5 runtime DLLs (including `Qt5Svg.dll`), platform/style/imageformats/iconengines/printsupport plugins, `qt.conf`
- `oscada.xml` (copied from `win32/oscada_client.xml`), `icons/`, `locale/`
- `openscada.bat` and `openscada_debug.bat`

The folder can be copied to any 64-bit Windows machine without installing MSYS2 or Qt.

## Running & Connecting to Remote OpenSCADA Stations
1. Launch `openscada.exe` (or `openscada.bat`) for a clean GUI launch without a console window. Use `openscada_debug.bat` (or `openscada_con.exe --help`) for console logs or CLI options.
2. In **QTStarter**, open **QTCfg** or **Vision**:
   - **Add a remote station in GUI:** open **QTCfg** -> **Transports** -> **External hosts** -> add host (`Transport = Sockets`, `Address = TCP:<ip>:10005`, remote user/password) and click **Save** (saved directly into `oscada.xml`).
   - **Or edit `oscada.xml` directly:** uncomment and edit the `<fld .../>` entry inside `<node id="sub_Transport"><tbl id="ExtTansp">`.
3. Open **Vision** — by default on Windows (`VCAstation = *`), it prompts to select a remote VCA station and user without requiring a local `VCAEngine`.
4. To auto-launch `QTCfg` or `Vision` immediately on startup, set `<prm id="StartMod">QTCfg</prm>` (or `Vision`) in `oscada.xml`.
5. UI language follows the Windows user locale automatically (UTF-8); uncomment `<prm id="Lang">uk_UA.UTF-8</prm>` or `en_US.UTF-8` in `oscada.xml` to override.
