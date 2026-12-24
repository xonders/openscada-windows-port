//OpenSCADA file: win32_compat.h
/***************************************************************************
 *   Windows (MinGW-w64 / UCRT64) compatibility layer for OpenSCADA        *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; version 2 of the License.               *
 ***************************************************************************/

#ifndef WIN32_COMPAT_H
#define WIN32_COMPAT_H

#ifdef _WIN32

#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <direct.h>
#include <sys/stat.h>

// Signal constants absent on MinGW/Windows CRT
#ifndef SIGPIPE
# define SIGPIPE	13
#endif
#ifndef SIGALRM
# define SIGALRM	14
#endif
#ifndef SIGUSR1
# define SIGUSR1	10
#endif
#ifndef SIGUSR2
# define SIGUSR2	12
#endif
#ifndef SIGCHLD
# define SIGCHLD	17
#endif

// Endianness & glibc declaration macros (used by ieee754.h and modules)
#ifndef __LITTLE_ENDIAN
# define __LITTLE_ENDIAN	1234
# define __BIG_ENDIAN		4321
# define __BYTE_ORDER		__LITTLE_ENDIAN
# define __FLOAT_WORD_ORDER	__LITTLE_ENDIAN
#endif

#ifndef __BEGIN_DECLS
# ifdef __cplusplus
#  define __BEGIN_DECLS extern "C" {
#  define __END_DECLS   }
# else
#  define __BEGIN_DECLS
#  define __END_DECLS
# endif
#endif

// Byte-swap helpers replacing glibc <byteswap.h>
#ifndef bswap_16
# define bswap_16(x) __builtin_bswap16(x)
#endif
#ifndef bswap_32
# define bswap_32(x) __builtin_bswap32(x)
#endif
#ifndef bswap_64
# define bswap_64(x) __builtin_bswap64(x)
#endif

// 2-argument POSIX mkdir(path, mode) overload (avoids macro collision with QDir::mkdir)
#ifdef __cplusplus
inline int mkdir( const char *path, int /*mode*/ ) { return _mkdir(path); }
#else
static inline int oscd_win32_mkdir( const char *path, int /*mode*/ ) { return _mkdir(path); }
# define mkdir(p, m) oscd_win32_mkdir((p), (m))
#endif

// Thread-safe POSIX time helpers missing in UCRT/MinGW default namespace
static inline struct tm *oscd_win32_gmtime_r( const time_t *timep, struct tm *result ) {
    return (gmtime_s(result, timep) == 0) ? result : NULL;
}
static inline struct tm *oscd_win32_localtime_r( const time_t *timep, struct tm *result ) {
    return (localtime_s(result, timep) == 0) ? result : NULL;
}
static inline time_t oscd_win32_timegm( struct tm *tm ) {
    return _mkgmtime(tm);
}
#ifndef gmtime_r
# define gmtime_r(t, r)    oscd_win32_gmtime_r((t), (r))
#endif
#ifndef localtime_r
# define localtime_r(t, r) oscd_win32_localtime_r((t), (r))
#endif
#ifndef timegm
# define timegm(tm)        oscd_win32_timegm((tm))
#endif

// Minimal utsname structure replacing <sys/utsname.h>
struct oscd_utsname {
    char sysname[65];
    char nodename[65];
    char release[65];
    char version[65];
    char machine[65];
};
#define utsname oscd_utsname

#ifdef __cplusplus
extern "C" {
#endif

int oscd_win32_uname( struct oscd_utsname *buf );
int oscd_win32_setenv( const char *name, const char *value, int overwrite );
int oscd_win32_unsetenv( const char *name );
char *oscd_win32_strptime( const char *s, const char *format, struct tm *tm );

int oscd_win32_ncpu( void );
unsigned long long oscd_win32_get_affinity( void );
int oscd_win32_set_affinity( unsigned long long mask );
unsigned long oscd_win32_gettid( void );
int oscd_win32_set_thread_priority( int prior );

void oscd_win32_wsa_init( void );
void oscd_win32_wsa_cleanup( void );

// Portable executable-relative path and locale helpers
const char *oscd_win32_exe_dir( void );
const char *oscd_win32_locale_dir( const char *fallback );
const char *oscd_win32_mod_dir( const char *fallback );
const char *oscd_win32_conf_file( const char *fallback );
const char *oscd_win32_ico_dir( const char *fallback );
const char *oscd_win32_doc_dir( const char *fallback );
const char *oscd_win32_start_cfg( const char *fallback );
const char *oscd_win32_data_dir( const char *fallback );
const char *oscd_win32_detect_lang( void );

// Native Windows project management helpers (replacing POSIX openscada-proj script)
int oscd_win32_valid_prj_name( const char *prj );
int oscd_win32_pid_alive( int pid );
int oscd_win32_mkdir_p( const char *path );
int oscd_win32_copy_file( const char *src, const char *dst );
int oscd_win32_copy_dir_rec( const char *src, const char *dst );
int oscd_win32_rmdir_rec( const char *path );
int oscd_win32_run_hidden( const char *cmdLine, const char *workDir );
int oscd_win32_syscall_read( const char *cmd, char **outBuf, size_t *outLen );

// Lightweight Win32 Event wrapper (avoids pulling <windows.h> into public headers)
void *oscd_win32_event_create( void );
void oscd_win32_event_destroy( void *evt );
void oscd_win32_event_signal( void *evt );
void oscd_win32_event_reset( void *evt );
// Returns 1 if signaled, 0 on timeout, -1 on error
int  oscd_win32_event_wait( void *evt, unsigned long timeout_ms );

#ifdef __cplusplus
}
#endif

#define uname    oscd_win32_uname
#define setenv   oscd_win32_setenv
#define unsetenv oscd_win32_unsetenv
#ifndef strptime
# define strptime oscd_win32_strptime
#endif

#endif // _WIN32

#endif // WIN32_COMPAT_H
