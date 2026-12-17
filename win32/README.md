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
