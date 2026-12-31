#!/usr/bin/env bash
set -euo pipefail

# Out-of-tree build script for OpenSCADA Windows (MSYS2 UCRT64)
# Stage 7 scope: Core + Sockets + SelfSystem + SSL + HTTP + UserProtocol + DBs + Archives + Qt UI + Web UI + VCAEngine + DAQ + Special

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
SRC_DIR="${SRC_DIR:-${ROOT_DIR}/openscada}"
BUILD_DIR="${BUILD_DIR:-${ROOT_DIR}/build-win32}"
DIST_DIR="${DIST_DIR:-${ROOT_DIR}/dist-win32}"
NETSNMP_DIR="${NETSNMP_DIR:-${BUILD_DIR}/deps/netsnmp}"
RUN_AUTORECONF="${RUN_AUTORECONF:-1}"
RUN_CONFIGURE="${RUN_CONFIGURE:-1}"

JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"

if [[ "${MSYSTEM:-}" != "UCRT64" ]]; then
    echo "WARNING: Expected MSYSTEM=UCRT64 (got '${MSYSTEM:-unset}')."
fi
export ACLOCAL_PATH="/ucrt64/share/aclocal${ACLOCAL_PATH:+:${ACLOCAL_PATH}}"

if [[ ! -f "${NETSNMP_DIR}/include/net-snmp/net-snmp-config.h" ]] || [[ ! -f "${NETSNMP_DIR}/lib/libnetsnmp.a" ]]; then
    echo "==> Building Net-SNMP dependency via win32/build_netsnmp.sh"
    NETSNMP_PREFIX="${NETSNMP_DIR}" "${SCRIPT_DIR}/build_netsnmp.sh"
fi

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
    echo "==> Configuring OpenSCADA (Qt Client + BD.SQLite + SSL + VCAEngine + ModBus + LogicLev + JavaLikeCalc + DAQGate + OPC_UA + SNMP + FSArch + Special)"
    ac_cv_func_malloc_0_nonnull=yes \
    ac_cv_func_realloc_0_nonnull=yes \
    CPPFLAGS="-I${NETSNMP_DIR}/include${CPPFLAGS:+ ${CPPFLAGS}}" \
    LDFLAGS="-L${NETSNMP_DIR}/lib${LDFLAGS:+ ${LDFLAGS}}" \
    "${SRC_DIR}/configure" \
        --build=x86_64-w64-mingw32 \
        --host=x86_64-w64-mingw32 \
        --prefix="${DIST_DIR}" \
        CoreLibNmToDlOpen=liboscada.dll \
        --disable-CoreLibVersion \
        --disable-AllModuls \
        --enable-SQLite \
        --enable-DBF \
        --enable-DBGate \
        --enable-ODBC \
        --enable-PostgreSQL \
        --enable-MySQL \
        --enable-FSArch \
        --enable-DBArch \
        --enable-JavaLikeCalc \
        --enable-DAQGate \
        --enable-ModBus \
        --enable-LogicLev \
        --enable-OPC_UA \
        --enable-SNMP \
        --enable-System \
        --enable-VCAEngine \
        --enable-FLibSYS \
        --enable-FLibMath \
        --enable-FLibComplex1 \
        --enable-SystemTests \
        --enable-Sockets=incl \
        --enable-SSL \
        --enable-SelfSystem=incl \
        --enable-HTTP \
        --enable-UserProtocol \
        --with-qt5=yes \
        --enable-QTStarter \
        --enable-QTCfg \
        --enable-Vision \
        --enable-WebCfg \
        --enable-WebCfgD \
        --enable-WebUser \
        --enable-WebVision \
        --disable-QtWebEngine \
        --disable-QtMultimediaEngine
fi

echo "==> Building with -j${JOBS}"
make -j"${JOBS}"

echo "==> Installing to ${DIST_DIR}"
make install

echo "==> Build finished successfully: ${DIST_DIR}"
