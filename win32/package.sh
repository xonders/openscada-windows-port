#!/usr/bin/env bash
set -euo pipefail

# Assemble a self-contained portable Windows client bundle for OpenSCADA (Stage 1).
# Run inside MSYS2 UCRT64 shell after win32/build.sh.

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-${ROOT_DIR}/build-win32}"
DIST_DIR="${DIST_DIR:-${ROOT_DIR}/dist-win32}"
PKG_DIR="${PKG_DIR:-${DIST_DIR}/OpenSCADA-Client}"
NETSNMP_MIBS_DIR="${NETSNMP_MIBS_DIR:-${BUILD_DIR}/deps/netsnmp/share/snmp/mibs}"
PROFILE="${PROFILE:-full}"
STRIP_BINARIES="${STRIP_BINARIES:-1}"
OVERWRITE_CONFIG="${OVERWRITE_CONFIG:-0}"

case "${PROFILE}" in
    full|client) ;;
    *)
        echo "ERROR: Unknown PROFILE='${PROFILE}'. Expected 'full' or 'client'." >&2
        exit 1
        ;;
esac

if [[ "${MSYSTEM:-}" != "UCRT64" ]]; then
    echo "WARNING: Expected MSYSTEM=UCRT64 (got '${MSYSTEM:-unset}')."
fi

if [[ ! -f "${DIST_DIR}/bin/openscada.exe" ]] || [[ ! -f "${DIST_DIR}/bin/liboscada.dll" ]]; then
    echo "ERROR: Build artifacts not found in ${DIST_DIR}/bin. Run win32/build.sh first." >&2
    exit 1
fi

echo "==> Preparing portable bundle directory: ${PKG_DIR}"
SAVED_CFG=""
if [[ "${OVERWRITE_CONFIG}" != "1" ]] && [[ -f "${PKG_DIR}/oscada.xml" ]]; then
    SAVED_CFG="$(mktemp)"
    cp -f "${PKG_DIR}/oscada.xml" "${SAVED_CFG}"
fi
rm -rf "${PKG_DIR}"
mkdir -p "${PKG_DIR}/modules" "${PKG_DIR}/icons" "${PKG_DIR}/locale"

echo "==> Copying OpenSCADA binaries and modules (profile: ${PROFILE})"
cp -f "${DIST_DIR}/bin/openscada.exe" "${PKG_DIR}/"
if [[ -f "${DIST_DIR}/bin/openscada_con.exe" ]]; then
    cp -f "${DIST_DIR}/bin/openscada_con.exe" "${PKG_DIR}/"
fi
cp -f "${DIST_DIR}/bin/liboscada.dll" "${PKG_DIR}/"
if [[ "${PROFILE}" == "client" ]]; then
    CLIENT_MODS=(
        bd_SQLite.dll
        tr_SSL.dll
        ui_QTStarter.dll
        ui_QTCfg.dll
        ui_Vision.dll
    )
    for mod in "${CLIENT_MODS[@]}"; do
        if [[ ! -f "${DIST_DIR}/lib/openscada/${mod}" ]]; then
            echo "ERROR: Required client module not found: ${DIST_DIR}/lib/openscada/${mod}" >&2
            exit 1
        fi
        cp -f "${DIST_DIR}/lib/openscada/${mod}" "${PKG_DIR}/modules/"
    done
else
    cp -f "${DIST_DIR}/lib/openscada/"*.dll "${PKG_DIR}/modules/"
    if [[ -f "${SCRIPT_DIR}/busybox.exe" ]]; then
        cp -f "${SCRIPT_DIR}/busybox.exe" "${PKG_DIR}/busybox.exe"
    fi
fi

echo "==> Copying client configuration, project template, icons, and localizations"
if [[ -n "${SAVED_CFG}" ]]; then
    mv -f "${SAVED_CFG}" "${PKG_DIR}/oscada.xml"
    echo "    Preserved existing oscada.xml (set OVERWRITE_CONFIG=1 to reset)"
else
    cp -f "${SCRIPT_DIR}/oscada_client.xml" "${PKG_DIR}/oscada.xml"
fi
if [[ "${PROFILE}" == "client" ]]; then
    if [[ -f "${SCRIPT_DIR}/oscada_start_client.xml" ]]; then
        cp -f "${SCRIPT_DIR}/oscada_start_client.xml" "${PKG_DIR}/oscada_start.xml"
    fi
else
    if [[ -f "${SCRIPT_DIR}/oscada_start.xml" ]]; then
        cp -f "${SCRIPT_DIR}/oscada_start.xml" "${PKG_DIR}/oscada_start.xml"
    fi
fi

if [[ -d "${ROOT_DIR}/data/icons" ]]; then
    cp -f "${ROOT_DIR}/data/icons/"* "${PKG_DIR}/icons/" 2>/dev/null || true
fi
if [[ -f "${ROOT_DIR}/data/openscada.png" ]]; then
    cp -f "${ROOT_DIR}/data/openscada.png" "${PKG_DIR}/icons/"
fi

if [[ -d "${DIST_DIR}/share/locale" ]]; then
    if [[ "${PROFILE}" == "client" ]]; then
        CLIENT_DOMAINS=(
            openscada.mo
            oscd_Sockets.mo
            oscd_SelfSystem.mo
            oscd_SQLite.mo
            oscd_SSL.mo
            oscd_QTStarter.mo
            oscd_QTCfg.mo
            oscd_Vision.mo
        )
        for lang_dir in "${DIST_DIR}/share/locale/"*; do
            [[ -d "${lang_dir}/LC_MESSAGES" ]] || continue
            lang="$(basename "${lang_dir}")"
            mkdir -p "${PKG_DIR}/locale/${lang}/LC_MESSAGES"
            for mo in "${CLIENT_DOMAINS[@]}"; do
                if [[ -f "${lang_dir}/LC_MESSAGES/${mo}" ]]; then
                    cp -f "${lang_dir}/LC_MESSAGES/${mo}" "${PKG_DIR}/locale/${lang}/LC_MESSAGES/"
                fi
            done
        done
    else
        cp -rf "${DIST_DIR}/share/locale/"* "${PKG_DIR}/locale/"
    fi
fi

if [[ "${PROFILE}" == "full" ]] && [[ -d "${NETSNMP_MIBS_DIR}" ]]; then
    echo "==> Copying Net-SNMP MIB files"
    mkdir -p "${PKG_DIR}/mibs"
    cp -f "${NETSNMP_MIBS_DIR}/"*.txt "${PKG_DIR}/mibs/" 2>/dev/null || true
fi

echo "==> Deploying Qt5 plugins"
QT_PLUGINS_DIR="${QT_PLUGINS_DIR:-$(qmake -query QT_INSTALL_PLUGINS 2>/dev/null || echo /ucrt64/share/qt5/plugins)}"
if [[ -z "${QT_PLUGINS_DIR}" ]] || [[ ! -d "${QT_PLUGINS_DIR}" ]]; then
    QT_PLUGINS_DIR="/ucrt64/share/qt5/plugins"
fi
# Convert Windows path from qmake (e.g. C:/msys64/...) to MSYS path if needed
if command -v cygpath >/dev/null 2>&1; then
    QT_PLUGINS_DIR="$(cygpath -u "${QT_PLUGINS_DIR}")"
fi
if [[ ! -f "${QT_PLUGINS_DIR}/platforms/qwindows.dll" ]]; then
    echo "ERROR: Qt5 plugins not found at ${QT_PLUGINS_DIR}." >&2
    exit 1
fi

mkdir -p "${PKG_DIR}/platforms" "${PKG_DIR}/styles" "${PKG_DIR}/imageformats" "${PKG_DIR}/printsupport"
cp -f "${QT_PLUGINS_DIR}/platforms/qwindows.dll" "${PKG_DIR}/platforms/"
if [[ -f "${QT_PLUGINS_DIR}/styles/qwindowsvistastyle.dll" ]]; then
    cp -f "${QT_PLUGINS_DIR}/styles/qwindowsvistastyle.dll" "${PKG_DIR}/styles/"
fi
if [[ -d "${QT_PLUGINS_DIR}/imageformats" ]]; then
    cp -f "${QT_PLUGINS_DIR}/imageformats/"*.dll "${PKG_DIR}/imageformats/" 2>/dev/null || true
fi
if [[ -d "${QT_PLUGINS_DIR}/printsupport" ]]; then
    cp -f "${QT_PLUGINS_DIR}/printsupport/"*.dll "${PKG_DIR}/printsupport/" 2>/dev/null || true
fi
if [[ -d "${QT_PLUGINS_DIR}/iconengines" ]]; then
    mkdir -p "${PKG_DIR}/iconengines"
    cp -f "${QT_PLUGINS_DIR}/iconengines/"*.dll "${PKG_DIR}/iconengines/" 2>/dev/null || true
fi
if [[ ! -f "${PKG_DIR}/imageformats/qsvg.dll" ]]; then
    echo "WARNING: qsvg.dll not found — SVG graphics will not render (install mingw-w64-ucrt-x86_64-qt5-svg)." >&2
fi

# Ensure Qt always loads plugins from the portable bundle, never from MSYS2
cat > "${PKG_DIR}/qt.conf" <<'EOF'
[Paths]
Plugins = .
EOF

echo "==> Resolving and copying transitive UCRT64 runtime DLLs"
copy_ucrt_deps() {
    local copied=0
    local bin dep base
    while IFS= read -r -d '' bin; do
        while IFS= read -r dep; do
            [[ -z "${dep}" ]] && continue
            base="$(basename "${dep}")"
            if [[ ! -f "${PKG_DIR}/${base}" ]]; then
                cp -f "${dep}" "${PKG_DIR}/"
                copied=$((copied + 1))
            fi
        done < <(ldd "${bin}" 2>/dev/null | awk '/=> \/ucrt64\/bin\// { print $3 }')
    done < <(find "${PKG_DIR}" -type f \( -iname '*.exe' -o -iname '*.dll' \) -print0)
    echo "${copied}"
}

pass=1
while true; do
    newly_copied="$(copy_ucrt_deps)"
    echo "    Dependency pass ${pass}: copied ${newly_copied} DLL(s)"
    if [[ "${newly_copied}" -eq 0 ]]; then
        break
    fi
    pass=$((pass + 1))
    if [[ "${pass}" -gt 10 ]]; then
        echo "WARNING: Stopped dependency resolution after 10 passes." >&2
        break
    fi
done

if [[ "${STRIP_BINARIES}" == "1" ]]; then
    echo "==> Stripping debug symbols from OpenSCADA binaries in portable bundle"
    strip --strip-unneeded "${PKG_DIR}/openscada.exe" "${PKG_DIR}/liboscada.dll" "${PKG_DIR}/modules/"*.dll
    if [[ -f "${PKG_DIR}/openscada_con.exe" ]]; then
        strip --strip-unneeded "${PKG_DIR}/openscada_con.exe"
    fi
fi

echo "==> Writing Windows batch launchers"
printf '@echo off\r\ncd /d "%%~dp0"\r\nstart "" "%%~dp0openscada.exe" %%*\r\n' \
    > "${PKG_DIR}/openscada.bat"
printf '@echo off\r\ncd /d "%%~dp0"\r\n"%%~dp0openscada_con.exe" --messLev=1 --log=10 %%*\r\npause\r\n' \
    > "${PKG_DIR}/openscada_debug.bat"

echo "==> Portable bundle ready:"
du -sh "${PKG_DIR}"
echo "    Path: ${PKG_DIR}"
echo "    Launch: openscada.exe (or openscada.bat / openscada_debug.bat)"
