#!/usr/bin/env bash
set -euo pipefail

# Build a standalone 64-bit Windows NSIS installer (.exe) from the full bundle
# with Full / Remote Client / Custom per-module selection.
# Run inside MSYS2 UCRT64 shell after win32/build.sh.

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
SRC_DIR="${SRC_DIR:-${ROOT_DIR}/openscada}"
DIST_DIR="${DIST_DIR:-${ROOT_DIR}/dist-win32}"
PKG_DIR="${PKG_DIR:-${DIST_DIR}/OpenSCADA-Client}"
EXTRA_STAGE_DIR="${EXTRA_STAGE_DIR:-}"

if [[ "${MSYSTEM:-}" != "UCRT64" ]]; then
    echo "WARNING: Expected MSYSTEM=UCRT64 (got '${MSYSTEM:-unset}')."
fi

if ! command -v makensis >/dev/null 2>&1; then
    echo "ERROR: makensis not found. Install mingw-w64-ucrt-x86_64-nsis in MSYS2." >&2
    exit 1
fi

# Extract OpenSCADA version from configure.ac unless overridden
BASE_VER="$(sed -n 's/^AC_INIT([^,]*,[[:space:]]*\[\([^]]*\)\].*/\1/p' "${SRC_DIR}/configure.ac" | head -n 1)"
BASE_VER="${BASE_VER:-0.9.9}"
UPSTREAM_REV="${UPSTREAM_REV:-5}"
LTS_TAG="${LTS_TAG:-LTS}"
FULL_VER="${BASE_VER}${UPSTREAM_REV:+-${UPSTREAM_REV}}${LTS_TAG:+ ${LTS_TAG}}"
FILE_VER="${BASE_VER}${UPSTREAM_REV:+-${UPSTREAM_REV}}${LTS_TAG:+-${LTS_TAG}}"
VI_PRODUCT_VERSION="${VI_PRODUCT_VERSION:-${BASE_VER}.${UPSTREAM_REV:-0}}"
RELEASE_SUFFIX="${RELEASE_SUFFIX--beta2}"
RELEASE_LABEL="${RELEASE_SUFFIX#-}"
APP_VERSION="${APP_VERSION:-${FULL_VER}${RELEASE_LABEL:+ (${RELEASE_LABEL})}}"
APP_FILE_VERSION="${APP_FILE_VERSION:-${FILE_VER}${RELEASE_SUFFIX}}"
OUT_FILE="${OUT_FILE:-${DIST_DIR}/OpenSCADA-${APP_FILE_VERSION}-win64-setup.exe}"

mkdir -p "${DIST_DIR}" "$(dirname "${OUT_FILE}")"

# Stage a clean temporary copy of the full portable bundle with the pristine default oscada.xml
# so local developer edits in dist-win32/OpenSCADA-Client/oscada.xml are never shipped in setup.exe.
STAGE_DIR="$(mktemp -d "${DIST_DIR}/nsis-stage.XXXXXX")"
trap 'rm -rf "${STAGE_DIR}"' EXIT

echo "==> Staging clean full portable bundle for installer"
PROFILE=full DIST_DIR="${DIST_DIR}" OVERWRITE_CONFIG=1 PKG_DIR="${STAGE_DIR}" bash "${SCRIPT_DIR}/package.sh"

EXTRA_FILES_NSH=""
if [[ -n "${EXTRA_STAGE_DIR}" && -d "${EXTRA_STAGE_DIR}" ]]; then
    echo "==> Copying extra staged files from ${EXTRA_STAGE_DIR}"
    cp -rf "${EXTRA_STAGE_DIR}/." "${STAGE_DIR}/"
    EXTRA_FILES_NSH="$(cd "${EXTRA_STAGE_DIR}" && find . -mindepth 1 -maxdepth 1 -printf '%P\n' | sort)"
fi

# ---------------------------------------------------------------------------
# Compute exact root-level runtime DLL dependency sets dynamically via ldd.
# Every *.dll in STAGE_DIR must belong to at least one runtime set.
# ---------------------------------------------------------------------------
echo "==> Computing runtime DLL dependency sets"
DEPS_NSH="${STAGE_DIR}/generated_deps.nsh"

declare -A STAGE_DLL_MAP=()
for f in "${STAGE_DIR}/"*.dll; do
    [[ -f "${f}" ]] || continue
    bn="$(basename "${f}")"
    STAGE_DLL_MAP["${bn,,}"]="${bn}"
done

collect_root_deps() {
    local -A seen=()
    local -a queue=("$@")
    local idx=0
    local bin bn path dep key next_dll

    while [[ "${idx}" -lt "${#queue[@]}" ]]; do
        bin="${queue[${idx}]}"
        idx=$((idx + 1))
        [[ -f "${bin}" ]] || continue

        bn="$(basename "${bin}")"
        if [[ "$(dirname "${bin}")" == "${STAGE_DIR}" ]] && [[ -n "${STAGE_DLL_MAP[${bn,,}]+x}" ]]; then
            seen["${STAGE_DLL_MAP[${bn,,}]}"]=1
        fi

        while IFS= read -r path; do
            [[ -z "${path}" ]] && continue
            [[ "${path}" == "not" ]] && continue
            dep="$(basename "${path}")"
            key="${dep,,}"
            if [[ -n "${STAGE_DLL_MAP[${key}]+x}" ]]; then
                next_dll="${STAGE_DLL_MAP[${key}]}"
                if [[ -z "${seen[${next_dll}]+x}" ]]; then
                    seen["${next_dll}"]=1
                    queue+=("${STAGE_DIR}/${next_dll}")
                fi
            fi
        done < <(ldd "${bin}" 2>/dev/null | awk '{
            for (i = 1; i <= NF; i++) {
                if ($i == "=>") {
                    print $(i + 1)
                    break
                }
            }
        }')
    done

    if [[ "${#seen[@]}" -gt 0 ]]; then
        printf '%s\n' "${!seen[@]}" | sort -u
    fi
}

# Helper to filter out DLLs already in one or more exclusion sets (passed as namerefs via files)
TMP_SETS_DIR="${STAGE_DIR}/.dep-sets"
mkdir -p "${TMP_SETS_DIR}"

# 1. Core / base runtime DLLs (executables, liboscada, core client modules, Qt5 plugins)
BASE_INPUTS=(
    "${STAGE_DIR}/openscada.exe"
    "${STAGE_DIR}/openscada_con.exe"
    "${STAGE_DIR}/liboscada.dll"
    "${STAGE_DIR}/modules/bd_SQLite.dll"
    "${STAGE_DIR}/modules/ui_QTStarter.dll"
    "${STAGE_DIR}/modules/ui_QTCfg.dll"
    "${STAGE_DIR}/modules/ui_Vision.dll"
)
while IFS= read -r -d '' p; do
    BASE_INPUTS+=("${p}")
done < <(find "${STAGE_DIR}/platforms" "${STAGE_DIR}/styles" "${STAGE_DIR}/imageformats" "${STAGE_DIR}/iconengines" "${STAGE_DIR}/printsupport" -type f -iname '*.dll' -print0 2>/dev/null)

collect_root_deps "${BASE_INPUTS[@]}" > "${TMP_SETS_DIR}/base.txt"

# 2. OpenSSL runtime DLLs (shared by SSL, OPC_UA, SNMP, FLibSYS, PostgreSQL, MySQL)
collect_root_deps "${STAGE_DIR}/modules/tr_SSL.dll" \
    | comm -23 - "${TMP_SETS_DIR}/base.txt" > "${TMP_SETS_DIR}/openssl.txt"

sort -u "${TMP_SETS_DIR}/base.txt" "${TMP_SETS_DIR}/openssl.txt" > "${TMP_SETS_DIR}/base_and_ssl.txt"

# 3. Feature-specific runtime DLLs (excluding base + OpenSSL)
collect_root_deps "${STAGE_DIR}/modules/daq_SNMP.dll" \
    | comm -23 - "${TMP_SETS_DIR}/base_and_ssl.txt" > "${TMP_SETS_DIR}/snmp.txt"

collect_root_deps "${STAGE_DIR}/modules/bd_PostgreSQL.dll" \
    | comm -23 - "${TMP_SETS_DIR}/base_and_ssl.txt" > "${TMP_SETS_DIR}/pg.txt"

collect_root_deps "${STAGE_DIR}/modules/bd_MySQL.dll" \
    | comm -23 - "${TMP_SETS_DIR}/base_and_ssl.txt" > "${TMP_SETS_DIR}/mariadb.txt"

collect_root_deps "${STAGE_DIR}/modules/ui_WebCfgD.dll" "${STAGE_DIR}/modules/ui_WebVision.dll" \
    | comm -23 - "${TMP_SETS_DIR}/base_and_ssl.txt" > "${TMP_SETS_DIR}/gd.txt"

# Ensure every remaining module's deps are covered!
sort -u "${TMP_SETS_DIR}/base.txt" \
        "${TMP_SETS_DIR}/openssl.txt" \
        "${TMP_SETS_DIR}/snmp.txt" \
        "${TMP_SETS_DIR}/pg.txt" \
        "${TMP_SETS_DIR}/mariadb.txt" \
        "${TMP_SETS_DIR}/gd.txt" > "${TMP_SETS_DIR}/covered.txt"

printf '%s\n' "${STAGE_DLL_MAP[@]}" | sort -u > "${TMP_SETS_DIR}/all_stage.txt"
UNCOVERED="$(comm -23 "${TMP_SETS_DIR}/all_stage.txt" "${TMP_SETS_DIR}/covered.txt")"
if [[ -n "${UNCOVERED}" ]]; then
    echo "ERROR: Uncovered root DLL(s) in ${STAGE_DIR}:" >&2
    echo "${UNCOVERED}" >&2
    exit 1
fi

echo "    BASE:    $(wc -l < "${TMP_SETS_DIR}/base.txt") DLL(s)"
echo "    OPENSSL: $(wc -l < "${TMP_SETS_DIR}/openssl.txt") DLL(s)"
echo "    SNMP:    $(wc -l < "${TMP_SETS_DIR}/snmp.txt") DLL(s)"
echo "    PG:      $(wc -l < "${TMP_SETS_DIR}/pg.txt") DLL(s)"
echo "    MARIADB: $(wc -l < "${TMP_SETS_DIR}/mariadb.txt") DLL(s)"
echo "    GD:      $(wc -l < "${TMP_SETS_DIR}/gd.txt") DLL(s)"
echo "    Total unique root DLLs: $(wc -l < "${TMP_SETS_DIR}/all_stage.txt") (0 uncovered)"

write_dll_macro() {
    local macro_name="$1"
    local list_file="$2"
    {
        echo "!macro ${macro_name}"
        echo '    SetOutPath "$INSTDIR"'
        while IFS= read -r dll; do
            [[ -z "${dll}" ]] && continue
            echo "    File \"\${PKG_DIR}\\${dll}\""
        done < "${list_file}"
        echo "!macroend"
        echo ""
    } >> "${DEPS_NSH}"
}

cat > "${DEPS_NSH}" <<'EOF'
; Auto-generated by win32/make_installer.sh — do not edit manually.
EOF
echo "" >> "${DEPS_NSH}"

write_dll_macro "INST_BASE_DLLS"    "${TMP_SETS_DIR}/base.txt"
write_dll_macro "INST_OPENSSL_DLLS" "${TMP_SETS_DIR}/openssl.txt"
write_dll_macro "INST_SNMP_DLLS"    "${TMP_SETS_DIR}/snmp.txt"
write_dll_macro "INST_PG_DLLS"      "${TMP_SETS_DIR}/pg.txt"
write_dll_macro "INST_MARIADB_DLLS" "${TMP_SETS_DIR}/mariadb.txt"
write_dll_macro "INST_GD_DLLS"      "${TMP_SETS_DIR}/gd.txt"

{
    echo "!macro INST_EXTRA_FILES"
    if [[ -n "${EXTRA_FILES_NSH}" ]]; then
        echo '    SetOutPath "$INSTDIR"'
        while IFS= read -r entry; do
            [[ -z "${entry}" ]] && continue
            if [[ -d "${EXTRA_STAGE_DIR}/${entry}" ]]; then
                echo "    SetOutPath \"\$INSTDIR\\${entry}\""
                echo "    File /r \"\${PKG_DIR}\\${entry}\\*.*\""
                echo '    SetOutPath "$INSTDIR"'
            else
                echo "    File \"\${PKG_DIR}\\${entry}\""
            fi
        done <<< "${EXTRA_FILES_NSH}"
    fi
    echo "!macroend"
    echo ""
} >> "${DEPS_NSH}"

rm -rf "${TMP_SETS_DIR}"

INST_SIZE_KB="$(du -sk "${STAGE_DIR}" | awk '{ print $1 }')"

WIN_STAGE_DIR="$(cygpath -w "${STAGE_DIR}")"
WIN_SCRIPT_DIR="$(cygpath -w "${SCRIPT_DIR}")"
WIN_LICENSE_FILE="$(cygpath -w "${SRC_DIR}/COPYING")"
WIN_OUT_FILE="$(cygpath -w "${OUT_FILE}")"
WIN_DEPS_NSH="$(cygpath -w "${DEPS_NSH}")"
WIN_CLIENT_START_XML="$(cygpath -w "${SCRIPT_DIR}/oscada_start_client.xml")"

NSIS_ARGS=(
    -INPUTCHARSET UTF8
    -V2
    -DAPP_VERSION="${APP_VERSION}"
    -DVI_PRODUCT_VERSION="${VI_PRODUCT_VERSION}"
    -DPKG_DIR="${WIN_STAGE_DIR}"
    -DWIN32_DIR="${WIN_SCRIPT_DIR}"
    -DLICENSE_FILE="${WIN_LICENSE_FILE}"
    -DOUT_FILE="${WIN_OUT_FILE}"
    -DINST_SIZE_KB="${INST_SIZE_KB}"
    -DDEPS_NSH="${WIN_DEPS_NSH}"
    -DCLIENT_START_XML="${WIN_CLIENT_START_XML}"
)
[[ -n "${APP_NAME:-}" ]] && NSIS_ARGS+=(-DAPP_NAME="${APP_NAME}")
[[ -n "${APP_DISPLAY_NAME:-}" ]] && NSIS_ARGS+=(-DAPP_DISPLAY_NAME="${APP_DISPLAY_NAME}")
[[ -n "${APP_PUBLISHER:-}" ]] && NSIS_ARGS+=(-DAPP_PUBLISHER="${APP_PUBLISHER}")
[[ -n "${APP_URL:-}" ]] && NSIS_ARGS+=(-DAPP_URL="${APP_URL}")

echo "==> Building NSIS installer: ${OUT_FILE}"
makensis "${NSIS_ARGS[@]}" "${WIN_SCRIPT_DIR}\\installer.nsi"

echo "==> Installer built successfully:"
ls -lh "${OUT_FILE}"
