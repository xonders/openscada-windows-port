#!/usr/bin/env bash
set -euo pipefail

# Out-of-tree build script for OpenSCADA Windows (MSYS2 UCRT64)
# Stage 1 scope: Core + Transport.Sockets + Protocol.SelfSystem + UI.(QTStarter, QTCfg, Vision)

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
SRC_DIR="${ROOT_DIR}/openscada"
BUILD_DIR="${ROOT_DIR}/build-win32"
DIST_DIR="${ROOT_DIR}/dist-win32"

JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"

if [[ "${MSYSTEM:-}" != "UCRT64" ]]; then
    echo "WARNING: Expected MSYSTEM=UCRT64 (got '${MSYSTEM:-unset}')."
fi

echo "==> Running autoreconf in ${SRC_DIR}"
(
    cd "${SRC_DIR}"
    autoreconf -fi
)

mkdir -p "${BUILD_DIR}"
cd "${BUILD_DIR}"

echo "==> Configuring OpenSCADA (Stage 1: Remote Qt Client)"
"${SRC_DIR}/configure" \
    --prefix="${DIST_DIR}" \
    CoreLibNmToDlOpen=liboscada.dll \
    --disable-CoreLibVersion \
    --disable-AllModuls \
    --enable-Sockets=incl \
    --enable-SelfSystem=incl \
    --with-qt5=yes \
    --enable-QTStarter \
    --enable-QTCfg \
    --enable-Vision \
    --disable-QtWebEngine \
    --disable-QtMultimediaEngine

echo "==> Building with -j${JOBS}"
make -j"${JOBS}"

echo "==> Installing to ${DIST_DIR}"
make install

echo "==> Build finished successfully: ${DIST_DIR}"
