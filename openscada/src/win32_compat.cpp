//OpenSCADA file: win32_compat.cpp
/***************************************************************************
 *   Windows (MinGW-w64 / UCRT64) compatibility layer for OpenSCADA        *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; version 2 of the License.               *
 ***************************************************************************/

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
# define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
# define NOMINMAX
#endif

#include <winsock2.h>
#include <windows.h>
#include <fcntl.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

#include "win32_compat.h"

static LONG s_wsaRefCnt = 0;

static std::wstring oscd_utf8_to_wide( const char *s )
{
    if(!s || !s[0]) return std::wstring();
    int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s, -1, NULL, 0);
    UINT cp = CP_UTF8;
    DWORD flags = MB_ERR_INVALID_CHARS;
    if(len <= 0) {
	cp = CP_ACP;
	flags = 0;
	len = MultiByteToWideChar(cp, flags, s, -1, NULL, 0);
    }
    if(len <= 1) return std::wstring();
    std::wstring res((size_t)(len - 1), L'\0');
    MultiByteToWideChar(cp, flags, s, -1, &res[0], len);
    return res;
}

static void oscd_append_win32_arg_w( std::wstring &dst, const std::wstring &arg )
{
    dst.push_back(L'"');
    size_t backslashes = 0;
    for(size_t i = 0; i < arg.size(); ++i) {
	wchar_t c = arg[i];
	if(c == L'\\') {
	    ++backslashes;
	} else if(c == L'"') {
	    dst.append(backslashes * 2 + 1, L'\\');
	    dst.push_back(L'"');
	    backslashes = 0;
	} else {
	    dst.append(backslashes, L'\\');
	    backslashes = 0;
	    dst.push_back(c);
	}
    }
    dst.append(backslashes * 2, L'\\');
    dst.push_back(L'"');
}

extern "C" {

int oscd_win32_uname( struct oscd_utsname *buf )
{
    if(!buf) return -1;
    memset(buf, 0, sizeof(*buf));

    strncpy(buf->sysname, "Windows", sizeof(buf->sysname) - 1);

    DWORD hostSz = sizeof(buf->nodename) - 1;
    if(!GetComputerNameA(buf->nodename, &hostSz))
	strncpy(buf->nodename, "localhost", sizeof(buf->nodename) - 1);

    // Query real OS version via RtlGetVersion (avoids GetVersionEx manifest capping)
    typedef LONG (WINAPI *RtlGetVersionPtr)(PRTL_OSVERSIONINFOW);
    HMODULE hNtdll = GetModuleHandleA("ntdll.dll");
    RTL_OSVERSIONINFOW rovi;
    memset(&rovi, 0, sizeof(rovi));
    rovi.dwOSVersionInfoSize = sizeof(rovi);
    if(hNtdll) {
	RtlGetVersionPtr fn = (RtlGetVersionPtr)GetProcAddress(hNtdll, "RtlGetVersion");
	if(fn && fn(&rovi) == 0) {
	    snprintf(buf->release, sizeof(buf->release), "%lu.%lu.%lu",
		(unsigned long)rovi.dwMajorVersion, (unsigned long)rovi.dwMinorVersion, (unsigned long)rovi.dwBuildNumber);
	    snprintf(buf->version, sizeof(buf->version), "Build %lu", (unsigned long)rovi.dwBuildNumber);
	}
    }
    if(!buf->release[0]) strncpy(buf->release, "10.0", sizeof(buf->release) - 1);

    SYSTEM_INFO si;
    GetNativeSystemInfo(&si);
    switch(si.wProcessorArchitecture) {
	case PROCESSOR_ARCHITECTURE_AMD64: strncpy(buf->machine, "x86_64", sizeof(buf->machine) - 1); break;
	case PROCESSOR_ARCHITECTURE_ARM64: strncpy(buf->machine, "aarch64", sizeof(buf->machine) - 1); break;
	case PROCESSOR_ARCHITECTURE_INTEL: strncpy(buf->machine, "i686", sizeof(buf->machine) - 1); break;
	default: strncpy(buf->machine, "unknown", sizeof(buf->machine) - 1); break;
    }

    return 0;
}

int oscd_win32_setenv( const char *name, const char *value, int overwrite )
{
    if(!name || !name[0]) return -1;
    if(!overwrite && getenv(name) != NULL) return 0;
    SetEnvironmentVariableA(name, value ? value : "");
    return _putenv_s(name, value ? value : "") == 0 ? 0 : -1;
}

int oscd_win32_unsetenv( const char *name )
{
    if(!name || !name[0]) return -1;
    SetEnvironmentVariableA(name, NULL);
    return _putenv_s(name, "") == 0 ? 0 : -1;
}

static bool parse_uint( const char *&s, int maxDigits, int minVal, int maxVal, int &out )
{
    if(!isdigit((unsigned char)*s)) return false;
    int val = 0, cnt = 0;
    while(cnt < maxDigits && isdigit((unsigned char)*s)) {
	val = val * 10 + (*s - '0');
	++s;
	++cnt;
    }
    if(val < minVal || val > maxVal) return false;
    out = val;
    return true;
}

static int match_name( const char *&s, const char *const *names, int count )
{
    for(int i = 0; i < count; ++i) {
	size_t len = strlen(names[i]);
	if(strncasecmp(s, names[i], len) == 0) {
	    s += len;
	    return i;
	}
    }
    return -1;
}

char *oscd_win32_strptime( const char *s, const char *format, struct tm *tm )
{
    if(!s || !format || !tm) return NULL;

    static const char *const abbrMonths[12] = {
	"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"
    };
    static const char *const fullMonths[12] = {
	"January","February","March","April","May","June",
	"July","August","September","October","November","December"
    };
    static const char *const abbrDays[7] = { "Sun","Mon","Tue","Wed","Thu","Fri","Sat" };
    static const char *const fullDays[7] = {
	"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"
    };

    const char *sp = s;
    const char *fp = format;
    int val = 0;

    while(*fp) {
	if(isspace((unsigned char)*fp)) {
	    while(isspace((unsigned char)*sp)) ++sp;
	    ++fp;
	    continue;
	}
	if(*fp != '%') {
	    if(*sp != *fp) return NULL;
	    ++sp; ++fp;
	    continue;
	}
	++fp;
	if(*fp == 'E' || *fp == 'O') ++fp; // POSIX modifiers
	switch(*fp) {
	    case '%':
		if(*sp != '%') return NULL;
		++sp; break;
	    case 'n': case 't':
		while(isspace((unsigned char)*sp)) ++sp;
		break;
	    case 'Y':
		if(!parse_uint(sp, 4, 0, 9999, val)) return NULL;
		tm->tm_year = val - 1900;
		break;
	    case 'y':
		if(!parse_uint(sp, 2, 0, 99, val)) return NULL;
		tm->tm_year = (val >= 69) ? val : (val + 100);
		break;
	    case 'm':
		if(!parse_uint(sp, 2, 1, 12, val)) return NULL;
		tm->tm_mon = val - 1;
		break;
	    case 'd': case 'e':
		while(*fp == 'e' && isspace((unsigned char)*sp)) ++sp;
		if(!parse_uint(sp, 2, 1, 31, val)) return NULL;
		tm->tm_mday = val;
		break;
	    case 'H':
		if(!parse_uint(sp, 2, 0, 23, val)) return NULL;
		tm->tm_hour = val;
		break;
	    case 'I':
		if(!parse_uint(sp, 2, 1, 12, val)) return NULL;
		tm->tm_hour = val % 12;
		break;
	    case 'M':
		if(!parse_uint(sp, 2, 0, 59, val)) return NULL;
		tm->tm_min = val;
		break;
	    case 'S':
		if(!parse_uint(sp, 2, 0, 60, val)) return NULL;
		tm->tm_sec = val;
		break;
	    case 'p':
		if(strncasecmp(sp, "PM", 2) == 0) {
		    if(tm->tm_hour < 12) tm->tm_hour += 12;
		    sp += 2;
		} else if(strncasecmp(sp, "AM", 2) == 0) {
		    if(tm->tm_hour == 12) tm->tm_hour = 0;
		    sp += 2;
		} else return NULL;
		break;
	    case 'b': case 'B': case 'h':
		val = match_name(sp, fullMonths, 12);
		if(val < 0) val = match_name(sp, abbrMonths, 12);
		if(val < 0) return NULL;
		tm->tm_mon = val;
		break;
	    case 'a': case 'A':
		val = match_name(sp, fullDays, 7);
		if(val < 0) val = match_name(sp, abbrDays, 7);
		if(val < 0) return NULL;
		tm->tm_wday = val;
		break;
	    case 'w':
		if(!parse_uint(sp, 1, 0, 6, val)) return NULL;
		tm->tm_wday = val;
		break;
	    case 'j':
		if(!parse_uint(sp, 3, 1, 366, val)) return NULL;
		tm->tm_yday = val - 1;
		break;
	    case 'F':
		sp = oscd_win32_strptime(sp, "%Y-%m-%d", tm);
		if(!sp) return NULL;
		break;
	    case 'T':
		sp = oscd_win32_strptime(sp, "%H:%M:%S", tm);
		if(!sp) return NULL;
		break;
	    case 'R':
		sp = oscd_win32_strptime(sp, "%H:%M", tm);
		if(!sp) return NULL;
		break;
	    case 'D':
		sp = oscd_win32_strptime(sp, "%m/%d/%y", tm);
		if(!sp) return NULL;
		break;
	    default:
		return NULL;
	}
	++fp;
    }

    return (char *)sp;
}

int oscd_win32_ncpu( void )
{
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return (si.dwNumberOfProcessors > 0) ? (int)si.dwNumberOfProcessors : 1;
}

unsigned long long oscd_win32_get_affinity( void )
{
    DWORD_PTR procMask = 0, sysMask = 0;
    if(GetProcessAffinityMask(GetCurrentProcess(), &procMask, &sysMask))
	return (unsigned long long)procMask;
    return 0;
}

int oscd_win32_set_affinity( unsigned long long mask )
{
    if(!mask) return -1;
    return SetProcessAffinityMask(GetCurrentProcess(), (DWORD_PTR)mask) ? 0 : -1;
}

unsigned long oscd_win32_gettid( void )
{
    return (unsigned long)GetCurrentThreadId();
}

int oscd_win32_set_thread_priority( int prior )
{
    int winPrio = THREAD_PRIORITY_NORMAL;
    if(prior < 0)       winPrio = THREAD_PRIORITY_BELOW_NORMAL;
    else if(prior >= 80) winPrio = THREAD_PRIORITY_HIGHEST;
    else if(prior > 0)  winPrio = THREAD_PRIORITY_ABOVE_NORMAL;
    return SetThreadPriority(GetCurrentThread(), winPrio) ? 0 : -1;
}

void oscd_win32_wsa_init( void )
{
    if(InterlockedIncrement(&s_wsaRefCnt) == 1) {
	_set_fmode(_O_BINARY);
	// Allow dlopen() of modules in subdirectories (e.g. modules/ui_*.dll)
	// to resolve Qt5/runtime DLLs located next to openscada.exe even under
	// LOAD_WITH_ALTERED_SEARCH_PATH without requiring PATH modification.
	const char *exeDir = oscd_win32_exe_dir();
	if(exeDir && exeDir[0]) {
	    char exeDirWin[MAX_PATH * 4];
	    strncpy(exeDirWin, exeDir, sizeof(exeDirWin) - 1);
	    exeDirWin[sizeof(exeDirWin) - 1] = '\0';
	    for(char *p = exeDirWin; *p; ++p)
		if(*p == '/') *p = '\\';
	    SetDllDirectoryA(exeDirWin);
	}
	WSADATA wsa;
	WSAStartup(MAKEWORD(2, 2), &wsa);
    }
}

void oscd_win32_wsa_cleanup( void )
{
    if(InterlockedDecrement(&s_wsaRefCnt) == 0)
	WSACleanup();
}

static bool oscd_win32_path_exists( const char *path, bool wantDir )
{
    DWORD attr = GetFileAttributesA(path);
    if(attr == INVALID_FILE_ATTRIBUTES) return false;
    return wantDir ? ((attr & FILE_ATTRIBUTE_DIRECTORY) != 0) : ((attr & FILE_ATTRIBUTE_DIRECTORY) == 0);
}

const char *oscd_win32_exe_dir( void )
{
    static char s_exeDir[MAX_PATH * 4] = {0};
    if(!s_exeDir[0]) {
	DWORD len = GetModuleFileNameA(NULL, s_exeDir, (DWORD)(sizeof(s_exeDir) - 1));
	if(len > 0 && len < sizeof(s_exeDir)) {
	    s_exeDir[len] = '\0';
	    for(char *p = s_exeDir; *p; ++p)
		if(*p == '\\') *p = '/';
	    char *slash = strrchr(s_exeDir, '/');
	    if(slash) *slash = '\0';
	} else {
	    strncpy(s_exeDir, ".", sizeof(s_exeDir) - 1);
	}
    }
    return s_exeDir;
}

const char *oscd_win32_locale_dir( const char *fallback )
{
    static char s_locDir[MAX_PATH * 4] = {0};
    if(!s_locDir[0]) {
	const char *exeDir = oscd_win32_exe_dir();
	snprintf(s_locDir, sizeof(s_locDir), "%s/locale", exeDir);
	if(!oscd_win32_path_exists(s_locDir, true)) {
	    snprintf(s_locDir, sizeof(s_locDir), "%s/../share/locale", exeDir);
	    if(!oscd_win32_path_exists(s_locDir, true))
		strncpy(s_locDir, fallback ? fallback : "", sizeof(s_locDir) - 1);
	}
    }
    return s_locDir;
}

const char *oscd_win32_mod_dir( const char *fallback )
{
    static char s_modDir[MAX_PATH * 4] = {0};
    if(!s_modDir[0]) {
	const char *exeDir = oscd_win32_exe_dir();
	snprintf(s_modDir, sizeof(s_modDir), "%s/modules", exeDir);
	if(!oscd_win32_path_exists(s_modDir, true)) {
	    snprintf(s_modDir, sizeof(s_modDir), "%s/../lib/openscada", exeDir);
	    if(!oscd_win32_path_exists(s_modDir, true))
		strncpy(s_modDir, fallback ? fallback : "", sizeof(s_modDir) - 1);
	}
    }
    return s_modDir;
}

const char *oscd_win32_conf_file( const char *fallback )
{
    static char s_confFile[MAX_PATH * 4] = {0};
    if(!s_confFile[0]) {
	const char *exeDir = oscd_win32_exe_dir();
	snprintf(s_confFile, sizeof(s_confFile), "%s/oscada.xml", exeDir);
	if(!oscd_win32_path_exists(s_confFile, false)) {
	    snprintf(s_confFile, sizeof(s_confFile), "%s/../etc/oscada.xml", exeDir);
	    if(!oscd_win32_path_exists(s_confFile, false))
		strncpy(s_confFile, fallback ? fallback : "", sizeof(s_confFile) - 1);
	}
    }
    return s_confFile;
}

const char *oscd_win32_ico_dir( const char *fallback )
{
    static char s_icoDir[MAX_PATH * 4] = {0};
    if(!s_icoDir[0]) {
	const char *exeDir = oscd_win32_exe_dir();
	char cand[MAX_PATH * 4];
	snprintf(cand, sizeof(cand), "%s/icons", exeDir);
	if(oscd_win32_path_exists(cand, true)) {
	    snprintf(s_icoDir, sizeof(s_icoDir), "icons;%s", cand);
	} else {
	    snprintf(cand, sizeof(cand), "%s/../share/openscada/icons", exeDir);
	    if(oscd_win32_path_exists(cand, true))
		snprintf(s_icoDir, sizeof(s_icoDir), "icons;%s", cand);
	    else
		strncpy(s_icoDir, fallback ? fallback : "icons", sizeof(s_icoDir) - 1);
	}
    }
    return s_icoDir;
}

const char *oscd_win32_doc_dir( const char *fallback )
{
    static char s_docDir[MAX_PATH * 4] = {0};
    if(!s_docDir[0]) {
	const char *exeDir = oscd_win32_exe_dir();
	char cand[MAX_PATH * 4];
	snprintf(cand, sizeof(cand), "%s/docs", exeDir);
	if(oscd_win32_path_exists(cand, true)) {
	    snprintf(s_docDir, sizeof(s_docDir), "docs;%s", cand);
	} else {
	    snprintf(cand, sizeof(cand), "%s/../share/openscada/docs", exeDir);
	    if(oscd_win32_path_exists(cand, true))
		snprintf(s_docDir, sizeof(s_docDir), "docs;%s", cand);
	    else if(exeDir && exeDir[0])
		snprintf(s_docDir, sizeof(s_docDir), "docs;%s/docs", exeDir);
	    else
		strncpy(s_docDir, fallback ? fallback : "docs", sizeof(s_docDir) - 1);
	}
    }
    return s_docDir;
}

const char *oscd_win32_start_cfg( const char *fallback )
{
    static char s_startCfg[MAX_PATH * 4] = {0};
    if(!s_startCfg[0]) {
	const char *exeDir = oscd_win32_exe_dir();
	snprintf(s_startCfg, sizeof(s_startCfg), "%s/oscada_start.xml", exeDir);
	if(!oscd_win32_path_exists(s_startCfg, false)) {
	    snprintf(s_startCfg, sizeof(s_startCfg), "%s/../etc/oscada_start.xml", exeDir);
	    if(!oscd_win32_path_exists(s_startCfg, false)) {
		snprintf(s_startCfg, sizeof(s_startCfg), "%s/oscada.xml", exeDir);
		if(!oscd_win32_path_exists(s_startCfg, false))
		    strncpy(s_startCfg, fallback ? fallback : "", sizeof(s_startCfg) - 1);
	    }
	}
    }
    return s_startCfg;
}

const char *oscd_win32_data_dir( const char *fallback )
{
    static char s_dataDir[MAX_PATH * 4] = {0};
    static int s_init = 0;
    if(!s_init) {
	s_init = 1;
	const char *exeDir = oscd_win32_exe_dir();
	char cand[MAX_PATH * 4];
	snprintf(cand, sizeof(cand), "%s/projects", exeDir);
	if(oscd_win32_path_exists(cand, true)) {
	    strncpy(s_dataDir, cand, sizeof(s_dataDir) - 1);
	} else if(fallback && fallback[0] && oscd_win32_path_exists(fallback, true)) {
	    strncpy(s_dataDir, fallback, sizeof(s_dataDir) - 1);
	}
    }
    return s_dataDir;
}

int oscd_win32_valid_prj_name( const char *prj )
{
    if(!prj || !prj[0] || strcmp(prj, ".") == 0 || strcmp(prj, "..") == 0) return 0;
    for(const char *p = prj; *p; ++p) {
	unsigned char c = (unsigned char)*p;
	if(c < 32 || c == '/' || c == '\\' || c == ':' || c == '*' ||
	   c == '?' || c == '"' || c == '<' || c == '>' || c == '|')
	    return 0;
    }
    return 1;
}

int oscd_win32_pid_alive( int pid )
{
    if(pid <= 0) return 0;
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD)pid);
    if(!h) return (GetLastError() == ERROR_ACCESS_DENIED) ? 1 : 0;
    DWORD code = 0;
    BOOL ok = GetExitCodeProcess(h, &code);
    CloseHandle(h);
    return (ok && code == STILL_ACTIVE) ? 1 : 0;
}

int oscd_win32_mkdir_p( const char *path )
{
    if(!path || !path[0]) return -1;
    char tmp[MAX_PATH * 4];
    strncpy(tmp, path, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';
    for(char *p = tmp; *p; ++p)
	if(*p == '\\') *p = '/';
    size_t len = strlen(tmp);
    while(len > 1 && tmp[len - 1] == '/' && !(len == 3 && tmp[1] == ':'))
	tmp[--len] = '\0';

    for(char *p = tmp + 1; *p; ++p) {
	if(*p == '/') {
	    if(p == tmp + 2 && tmp[1] == ':') continue; // Skip drive root "C:/"
	    *p = '\0';
	    if(!oscd_win32_path_exists(tmp, true)) _mkdir(tmp);
	    *p = '/';
	}
    }
    if(oscd_win32_path_exists(tmp, true)) return 0;
    return (_mkdir(tmp) == 0 || oscd_win32_path_exists(tmp, true)) ? 0 : -1;
}

int oscd_win32_copy_file( const char *src, const char *dst )
{
    if(!src || !src[0] || !dst || !dst[0]) return -1;
    return CopyFileA(src, dst, FALSE) ? 0 : -1;
}

int oscd_win32_copy_dir_rec( const char *src, const char *dst )
{
    if(!src || !src[0] || !dst || !dst[0]) return -1;
    if(oscd_win32_mkdir_p(dst) != 0) return -1;

    char pat[MAX_PATH * 4];
    snprintf(pat, sizeof(pat), "%s/*", src);
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(pat, &fd);
    if(hFind == INVALID_HANDLE_VALUE) return 0;

    int rc = 0;
    do {
	if(strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
	char sChild[MAX_PATH * 4], dChild[MAX_PATH * 4];
	snprintf(sChild, sizeof(sChild), "%s/%s", src, fd.cFileName);
	snprintf(dChild, sizeof(dChild), "%s/%s", dst, fd.cFileName);
	if(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
	    if(oscd_win32_copy_dir_rec(sChild, dChild) != 0) rc = -1;
	} else {
	    if(!CopyFileA(sChild, dChild, FALSE)) rc = -1;
	}
    } while(FindNextFileA(hFind, &fd));

    FindClose(hFind);
    return rc;
}

int oscd_win32_rmdir_rec( const char *path )
{
    if(!path || !path[0] || strstr(path, "..") != NULL) return -1;
    size_t len = strlen(path);
    if(len <= 3 && path[1] == ':') return -1; // Refuse drive roots like "C:/"

    char pat[MAX_PATH * 4];
    snprintf(pat, sizeof(pat), "%s/*", path);
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(pat, &fd);
    if(hFind != INVALID_HANDLE_VALUE) {
	do {
	    if(strcmp(fd.cFileName, ".") == 0 || strcmp(fd.cFileName, "..") == 0) continue;
	    char child[MAX_PATH * 4];
	    snprintf(child, sizeof(child), "%s/%s", path, fd.cFileName);
	    if(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
		oscd_win32_rmdir_rec(child);
	    } else {
		SetFileAttributesA(child, FILE_ATTRIBUTE_NORMAL);
		DeleteFileA(child);
	    }
	} while(FindNextFileA(hFind, &fd));
	FindClose(hFind);
    }
    SetFileAttributesA(path, FILE_ATTRIBUTE_NORMAL);
    return RemoveDirectoryA(path) ? 0 : -1;
}

int oscd_win32_run_hidden( const char *cmdLine, const char *workDir )
{
    if(!cmdLine || !cmdLine[0]) return -1;
    char cmdBuf[4096];
    strncpy(cmdBuf, cmdLine, sizeof(cmdBuf) - 1);
    cmdBuf[sizeof(cmdBuf) - 1] = '\0';

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    memset(&pi, 0, sizeof(pi));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    if(!CreateProcessA(NULL, cmdBuf, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, workDir, &si, &pi))
	return -1;

    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD exitCode = 1;
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return (int)exitCode;
}

int oscd_win32_syscall_read( const char *cmd, char **outBuf, size_t *outLen )
{
    if(!cmd || !outBuf || !outLen) return -1;
    *outBuf = NULL;
    *outLen = 0;

    // Prefer bundled busybox-w32 (POSIX sh + UTF-8 applets); fall back to cmd.exe
    char bbPath[MAX_PATH * 4];
    const char *exeDir = oscd_win32_exe_dir();
    snprintf(bbPath, sizeof(bbPath), "%s/busybox.exe", exeDir ? exeDir : ".");
    bool useBusyBox = oscd_win32_path_exists(bbPath, false);

    std::wstring wApp;
    std::wstring cmdLine;
    std::wstring wCmd = oscd_utf8_to_wide(cmd);
    if(useBusyBox) {
	wApp = oscd_utf8_to_wide(bbPath);
	for(size_t i = 0; i < wApp.size(); ++i)
	    if(wApp[i] == L'/') wApp[i] = L'\\';
	oscd_append_win32_arg_w(cmdLine, wApp);
	cmdLine += L" sh -c ";
	oscd_append_win32_arg_w(cmdLine, wCmd);
    } else {
	wchar_t comspec[MAX_PATH] = {0};
	DWORD n = GetEnvironmentVariableW(L"COMSPEC", comspec, MAX_PATH);
	std::wstring wComspec = (n > 0 && n < MAX_PATH) ? std::wstring(comspec) : std::wstring(L"cmd.exe");
	oscd_append_win32_arg_w(cmdLine, wComspec);
	cmdLine += L" /c ";
	cmdLine += wCmd;
    }

    SECURITY_ATTRIBUTES sa;
    memset(&sa, 0, sizeof(sa));
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE hRead = NULL, hWrite = NULL;
    if(!CreatePipe(&hRead, &hWrite, &sa, 0)) return -1;
    SetHandleInformation(hRead, HANDLE_FLAG_INHERIT, 0);

    HANDLE hNulIn = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
	&sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    HANDLE hErr = GetStdHandle(STD_ERROR_HANDLE);
    HANDLE hNulErr = INVALID_HANDLE_VALUE;
    if(!hErr || hErr == INVALID_HANDLE_VALUE) {
	hNulErr = CreateFileW(L"NUL", GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
	    &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	hErr = hNulErr;
    }

    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&si, 0, sizeof(si));
    memset(&pi, 0, sizeof(pi));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdInput = (hNulIn != INVALID_HANDLE_VALUE) ? hNulIn : NULL;
    si.hStdOutput = hWrite;
    si.hStdError = (hErr != INVALID_HANDLE_VALUE) ? hErr : NULL;

    std::vector<wchar_t> cmdVec(cmdLine.begin(), cmdLine.end());
    cmdVec.push_back(L'\0');

    BOOL ok = CreateProcessW(useBusyBox ? wApp.c_str() : NULL, &cmdVec[0],
	NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi);

    // Close child-side handles immediately so ReadFile terminates when child exits
    CloseHandle(hWrite);
    if(hNulIn != INVALID_HANDLE_VALUE) CloseHandle(hNulIn);
    if(hNulErr != INVALID_HANDLE_VALUE) CloseHandle(hNulErr);

    if(!ok) {
	CloseHandle(hRead);
	return -1;
    }

    size_t cap = 8192;
    size_t len = 0;
    char *buf = (char *)malloc(cap + 1);
    if(!buf) {
	CloseHandle(hRead);
	WaitForSingleObject(pi.hProcess, INFINITE);
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return -1;
    }

    char chunk[8192];
    DWORD got = 0;
    bool memErr = false;
    while(ReadFile(hRead, chunk, sizeof(chunk), &got, NULL) && got > 0) {
	if(len + got > cap) {
	    size_t newCap = cap * 2;
	    while(newCap < len + got) newCap *= 2;
	    char *nbuf = (char *)realloc(buf, newCap + 1);
	    if(!nbuf) { memErr = true; break; }
	    buf = nbuf;
	    cap = newCap;
	}
	memcpy(buf + len, chunk, got);
	len += got;
    }

    CloseHandle(hRead);
    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    if(memErr) {
	free(buf);
	return -1;
    }
    buf[len] = '\0';
    *outBuf = buf;
    *outLen = len;
    return 0;
}

const char *oscd_win32_detect_lang( void )
{
    static char s_lang[64] = {0};
    if(!s_lang[0]) {
	WCHAR wloc[LOCALE_NAME_MAX_LENGTH] = {0};
	if(GetUserDefaultLocaleName(wloc, LOCALE_NAME_MAX_LENGTH) > 0) {
	    int pos = 0, dashes = 0;
	    for(int i = 0; wloc[i] && pos < (int)sizeof(s_lang) - 8; ++i) {
		WCHAR c = wloc[i];
		if(c == L'-' || c == L'_') {
		    if(++dashes > 1) break;
		    s_lang[pos++] = '_';
		} else if((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9')) {
		    s_lang[pos++] = (char)c;
		}
	    }
	    if(pos >= 2) {
		s_lang[pos] = '\0';
		strcat(s_lang, ".UTF-8");
	    } else {
		s_lang[0] = '\0';
	    }
	}
    }
    return s_lang;
}

void *oscd_win32_event_create( void )
{
    return (void *)CreateEventA(NULL, FALSE, FALSE, NULL);
}

void oscd_win32_event_destroy( void *evt )
{
    if(evt) CloseHandle((HANDLE)evt);
}

void oscd_win32_event_signal( void *evt )
{
    if(evt) SetEvent((HANDLE)evt);
}

void oscd_win32_event_reset( void *evt )
{
    if(evt) ResetEvent((HANDLE)evt);
}

int oscd_win32_event_wait( void *evt, unsigned long timeout_ms )
{
    if(!evt) {
	Sleep(timeout_ms);
	return 0;
    }
    DWORD res = WaitForSingleObject((HANDLE)evt, (DWORD)timeout_ms);
    if(res == WAIT_OBJECT_0) return 1;
    if(res == WAIT_TIMEOUT)  return 0;
    return -1;
}

} // extern "C"

#endif // _WIN32
