#!/usr/bin/env bash
set -euo pipefail

# Build a standalone 64-bit Windows NSIS installer (.exe) from the portable bundle.
# Run inside MSYS2 UCRT64 shell after win32/build.sh (and win32/package.sh).

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
DIST_DIR="${DIST_DIR:-${ROOT_DIR}/dist-win32}"
PKG_DIR="${PKG_DIR:-${DIST_DIR}/OpenSCADA-Client}"

if [[ "${MSYSTEM:-}" != "UCRT64" ]]; then
    echo "WARNING: Expected MSYSTEM=UCRT64 (got '${MSYSTEM:-unset}')."
fi

if ! command -v makensis >/dev/null 2>&1; then
    echo "ERROR: makensis not found. Install mingw-w64-ucrt-x86_64-nsis in MSYS2." >&2
    exit 1
fi

# Extract OpenSCADA version from configure.ac unless overridden
BASE_VER="$(sed -n 's/^AC_INIT(\[OpenSCADA\],\[\([^]]*\)\].*/\1/p' "${ROOT_DIR}/openscada/configure.ac" | head -n 1)"
BASE_VER="${BASE_VER:-0.9.9}"
RELEASE_SUFFIX="${RELEASE_SUFFIX--beta1}"
APP_VERSION="${APP_VERSION:-${BASE_VER}${RELEASE_SUFFIX}}"
OUT_FILE="${OUT_FILE:-${DIST_DIR}/OpenSCADA-${APP_VERSION}-win64-setup.exe}"

# Stage a clean temporary copy of the portable bundle with the pristine default oscada.xml
# so local developer edits in dist-win32/OpenSCADA-Client/oscada.xml are never shipped in setup.exe.
STAGE_DIR="$(mktemp -d "${DIST_DIR}/nsis-stage.XXXXXX")"
trap 'rm -rf "${STAGE_DIR}"' EXIT

echo "==> Staging clean portable bundle for installer"
OVERWRITE_CONFIG=1 PKG_DIR="${STAGE_DIR}" bash "${SCRIPT_DIR}/package.sh"

INST_SIZE_KB="$(du -sk "${STAGE_DIR}" | awk '{ print $1 }')"

WIN_STAGE_DIR="$(cygpath -w "${STAGE_DIR}")"
WIN_SCRIPT_DIR="$(cygpath -w "${SCRIPT_DIR}")"
WIN_LICENSE_FILE="$(cygpath -w "${ROOT_DIR}/openscada/COPYING")"
WIN_OUT_FILE="$(cygpath -w "${OUT_FILE}")"

echo "==> Building NSIS installer: ${OUT_FILE}"
makensis \
    -V2 \
    -DAPP_VERSION="${APP_VERSION}" \
    -DPKG_DIR="${WIN_STAGE_DIR}" \
    -DWIN32_DIR="${WIN_SCRIPT_DIR}" \
    -DLICENSE_FILE="${WIN_LICENSE_FILE}" \
    -DOUT_FILE="${WIN_OUT_FILE}" \
    -DINST_SIZE_KB="${INST_SIZE_KB}" \
    "${WIN_SCRIPT_DIR}\\installer.nsi"

echo "==> Installer built successfully:"
ls -lh "${OUT_FILE}"
