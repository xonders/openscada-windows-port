#!/usr/bin/env bash
set -euo pipefail

# Out-of-tree build script for OpenSCADA Windows (MSYS2 UCRT64)
# Stage 3 scope: Core + Sockets + SelfSystem + SQLite + QTStarter/QTCfg/Vision + VCAEngine + ModBus + LogicLev + JavaLikeCalc + DAQGate + FSArch + Special

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
SRC_DIR="${SRC_DIR:-${ROOT_DIR}/openscada}"
BUILD_DIR="${BUILD_DIR:-${ROOT_DIR}/build-win32}"
DIST_DIR="${DIST_DIR:-${ROOT_DIR}/dist-win32}"
RUN_AUTORECONF="${RUN_AUTORECONF:-1}"
RUN_CONFIGURE="${RUN_CONFIGURE:-1}"

JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"

if [[ "${MSYSTEM:-}" != "UCRT64" ]]; then
    echo "WARNING: Expected MSYSTEM=UCRT64 (got '${MSYSTEM:-unset}')."
fi
export ACLOCAL_PATH="/ucrt64/share/aclocal${ACLOCAL_PATH:+:${ACLOCAL_PATH}}"

if [[ "${RUN_AUTORECONF}" == "1" || ! -x "${SRC_DIR}/configure" ]]; then
    echo "==> Running autoreconf in ${SRC_DIR}"
    (
        cd "${SRC_DIR}"
        autoreconf -fi
    )
fi

mkdir -p "${BUILD_DIR}"
cd "${BUILD_DIR}"

if [[ "${RUN_CONFIGURE}" == "1" || ! -f "${BUILD_DIR}/Makefile" ]]; then
    echo "==> Configuring OpenSCADA (Stage 3: Qt Client + BD.SQLite + VCAEngine + ModBus + LogicLev + JavaLikeCalc + DAQGate + FSArch + Special)"
    "${SRC_DIR}/configure" \
        --build=x86_64-w64-mingw32 \
        --host=x86_64-w64-mingw32 \
        --prefix="${DIST_DIR}" \
        CoreLibNmToDlOpen=liboscada.dll \
        --disable-CoreLibVersion \
        --disable-AllModuls \
        --enable-SQLite \
        --enable-FSArch \
        --enable-JavaLikeCalc \
        --enable-DAQGate \
        --enable-ModBus \
        --enable-LogicLev \
        --enable-VCAEngine \
        --enable-FLibSYS \
        --enable-FLibMath \
        --enable-FLibComplex1 \
        --enable-SystemTests \
        --enable-Sockets=incl \
        --enable-SelfSystem=incl \
        --with-qt5=yes \
        --enable-QTStarter \
        --enable-QTCfg \
        --enable-Vision \
        --disable-QtWebEngine \
        --disable-QtMultimediaEngine
fi

echo "==> Building with -j${JOBS}"
make -j"${JOBS}"

echo "==> Installing to ${DIST_DIR}"
make install

echo "==> Build finished successfully: ${DIST_DIR}"
