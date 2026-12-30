#!/usr/bin/env bash
set -euo pipefail

# Build static Net-SNMP library (snmplib) and standard MIBs for OpenSCADA Windows (MSYS2 UCRT64).
# Installs into build-win32/deps/netsnmp so nothing is polluted in /ucrt64.

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-${ROOT_DIR}/build-win32}"
DEPS_DIR="${BUILD_DIR}/deps"
SRC_CACHE_DIR="${DEPS_DIR}/src"
NETSNMP_PREFIX="${NETSNMP_PREFIX:-${DEPS_DIR}/netsnmp}"
NETSNMP_WORK="${DEPS_DIR}/netsnmp-src"
JOBS="${JOBS:-$(nproc 2>/dev/null || echo 4)}"

if [[ "${MSYSTEM:-}" != "UCRT64" ]]; then
    echo "WARNING: Expected MSYSTEM=UCRT64 (got '${MSYSTEM:-unset}')."
fi

if [[ -f "${NETSNMP_PREFIX}/include/net-snmp/net-snmp-config.h" ]] && \
   [[ -f "${NETSNMP_PREFIX}/lib/libnetsnmp.a" ]] && \
   [[ -f "${NETSNMP_PREFIX}/share/snmp/mibs/SNMPv2-MIB.txt" ]]; then
    echo "==> Net-SNMP already built at ${NETSNMP_PREFIX}"
    exit 0
fi

mkdir -p "${SRC_CACHE_DIR}" "${NETSNMP_PREFIX}"

NETSNMP_VER="${NETSNMP_VER:-5.9.5.2}"
TARBALL="${SRC_CACHE_DIR}/net-snmp-${NETSNMP_VER}.tar.gz"

download_tarball() {
    local ver="$1"
    local dst="$2"
    local urls=(
        "https://github.com/net-snmp/net-snmp/releases/download/v${ver}/net-snmp-${ver}.tar.gz"
        "https://sourceforge.net/projects/net-snmp/files/net-snmp/${ver}/net-snmp-${ver}.tar.gz/download"
    )
    for url in "${urls[@]}"; do
        echo "==> Trying download: ${url}"
        if curl -fL --retry 2 --connect-timeout 20 -o "${dst}.part" "${url}"; then
            if tar -tzf "${dst}.part" >/dev/null 2>&1; then
                mv -f "${dst}.part" "${dst}"
                return 0
            fi
            rm -f "${dst}.part"
        else
            rm -f "${dst}.part"
        fi
    done
    return 1
}

if [[ ! -f "${TARBALL}" ]]; then
    if ! download_tarball "${NETSNMP_VER}" "${TARBALL}"; then
        if [[ "${NETSNMP_VER}" != "5.9.4" ]]; then
            echo "==> Falling back to Net-SNMP 5.9.4"
            NETSNMP_VER="5.9.4"
            TARBALL="${SRC_CACHE_DIR}/net-snmp-${NETSNMP_VER}.tar.gz"
            if [[ ! -f "${TARBALL}" ]]; then
                download_tarball "${NETSNMP_VER}" "${TARBALL}"
            fi
        else
            echo "ERROR: Failed to download Net-SNMP source tarball." >&2
            exit 1
        fi
    fi
fi

echo "==> Extracting net-snmp-${NETSNMP_VER}"
rm -rf "${NETSNMP_WORK}"
mkdir -p "${NETSNMP_WORK}"
tar -xzf "${TARBALL}" -C "${NETSNMP_WORK}" --strip-components=1

cd "${NETSNMP_WORK}"

# MinGW/MSYS2 UCRT64 flags for Net-SNMP snmplib + OpenSSL 4.x + GCC 16
export CFLAGS="${CFLAGS:--O2 -Wno-implicit-function-declaration -Wno-incompatible-pointer-types}"
export LDFLAGS="${LDFLAGS:-}"

echo "==> Configuring Net-SNMP ${NETSNMP_VER} (static snmplib + mibs)"
./configure \
    --build=x86_64-w64-mingw32 \
    --host=x86_64-w64-mingw32 \
    --prefix="${NETSNMP_PREFIX}" \
    --enable-static \
    --disable-shared \
    --disable-agent \
    --disable-applications \
    --disable-manuals \
    --disable-scripts \
    --disable-embedded-perl \
    --without-perl-modules \
    --without-python-modules \
    --with-openssl=/ucrt64 \
    --with-default-snmp-version=3 \
    --with-sys-contact="root@localhost" \
    --with-sys-location="Unknown" \
    --with-logfile="none" \
    --with-persistent-directory="none" \
    --with-defaults

echo "==> Building snmplib with -j${JOBS}"
make -C snmplib -j"${JOBS}"

echo "==> Installing headers, libnetsnmp.a, and MIBs to ${NETSNMP_PREFIX}"
make installheaders
if make -n installlocalheaders >/dev/null 2>&1; then
    make installlocalheaders
fi
make -C snmplib install
make -C mibs install

# Remove libtool .la file so OpenSCADA's libtool links libnetsnmp.a cleanly into daq_SNMP.dll
rm -f "${NETSNMP_PREFIX}/lib/libnetsnmp.la"

echo "==> Checking installed artifacts"
ls -la "${NETSNMP_PREFIX}/lib/libnetsnmp.a" "${NETSNMP_PREFIX}/include/net-snmp/net-snmp-config.h" "${NETSNMP_PREFIX}/share/snmp/mibs/SNMPv2-MIB.txt"
grep -E "NETSNMP_DISABLE_DES|HAVE_OPENSSL|USM_PRIV" "${NETSNMP_PREFIX}/include/net-snmp/net-snmp-config.h" || true
echo "==> Net-SNMP ${NETSNMP_VER} build complete: ${NETSNMP_PREFIX}"
