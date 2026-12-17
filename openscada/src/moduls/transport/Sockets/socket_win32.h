//OpenSCADA module Transport.Sockets file: socket_win32.h
/***************************************************************************
 *   Winsock2 helpers for Transport.Sockets on Windows (MinGW-w64)         *
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; version 2 of the License.               *
 ***************************************************************************/

#ifndef SOCKET_WIN32_H
#define SOCKET_WIN32_H

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
# define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
# define NOMINMAX
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>

#ifndef SHUT_RDWR
# define SHUT_RDWR SD_BOTH
#endif

namespace Sockets
{

static inline int sockLastErr( ) { return WSAGetLastError(); }

static inline std::string sockErrStr( int err )
{
    char buf[256] = {0};
    DWORD len = FormatMessageA(
	FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
	NULL, (DWORD)err, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
	buf, sizeof(buf) - 1, NULL);
    while(len > 0 && (buf[len - 1] == '\r' || buf[len - 1] == '\n' || buf[len - 1] == ' '))
	buf[--len] = 0;
    return len ? std::string(buf) : std::string("WSA error");
}

static inline bool sockIsAgain( int err )      { return err == WSAEWOULDBLOCK; }
static inline bool sockIsInProgress( int err ) { return err == WSAEWOULDBLOCK || err == WSAEINPROGRESS; }
static inline bool sockIsIntr( int err )       { return err == WSAEINTR; }

static inline int sockSetNonBlock( int fd )
{
    u_long mode = 1;
    return ioctlsocket((SOCKET)fd, FIONBIO, &mode);
}

static inline int sockClose( int fd )
{
    return closesocket((SOCKET)fd);
}

static inline ssize_t sockRead( int fd, void *buf, size_t len )
{
    return recv((SOCKET)fd, (char*)buf, (int)len, 0);
}

static inline ssize_t sockWrite( int fd, const void *buf, size_t len )
{
    return send((SOCKET)fd, (const char*)buf, (int)len, 0);
}

static inline socklen_t sockAddrLen( const sockaddr_storage &ss )
{
    return (((const sockaddr*)&ss)->sa_family == AF_INET6)
	? (socklen_t)sizeof(sockaddr_in6)
	: (socklen_t)sizeof(sockaddr_in);
}

// Interruptible non-blocking connect wait (checks both writefds and exceptfds per Winsock2 rules)
static inline int sockConnectWait( int fd, int timeoutMs, int &outErr )
{
    int remMs = timeoutMs;
    outErr = 0;
    while(remMs > 0) {
	if(OSCADA::TSYS::taskEndRun() || (OSCADA::SYS && OSCADA::SYS->stopSignal())) {
	    outErr = WSAEINTR;
	    return -1;
	}
	int slice = (remMs > 200) ? 200 : remMs;
	struct timeval tv;
	tv.tv_sec = slice / 1000;
	tv.tv_usec = (slice % 1000) * 1000;
	fd_set wfds, efds;
	FD_ZERO(&wfds); FD_SET((SOCKET)fd, &wfds);
	FD_ZERO(&efds); FD_SET((SOCKET)fd, &efds);
	int kz = select(0, NULL, &wfds, &efds, &tv);
	if(kz < 0) {
	    outErr = WSAGetLastError();
	    return -1;
	}
	if(kz > 0) {
	    int soErr = 0;
	    socklen_t slen = sizeof(soErr);
	    if(getsockopt((SOCKET)fd, SOL_SOCKET, SO_ERROR, (char*)&soErr, &slen) != 0) {
		outErr = WSAGetLastError();
		return -1;
	    }
	    outErr = soErr;
	    return (soErr == 0 && FD_ISSET((SOCKET)fd, &wfds)) ? 0 : -1;
	}
	remMs -= slice;
    }
    outErr = WSAETIMEDOUT;
    return -1;
}

// Interruptible select wait for read or write in 200 ms slices
static inline int sockSelectWait( int fd, bool forWrite, int timeoutMs )
{
    int remMs = (timeoutMs < 0) ? 0 : timeoutMs;
    do {
	if(OSCADA::TSYS::taskEndRun() || (OSCADA::SYS && OSCADA::SYS->stopSignal())) {
	    WSASetLastError(WSAEINTR);
	    return -1;
	}
	int slice = (remMs > 200) ? 200 : remMs;
	struct timeval tv;
	tv.tv_sec = slice / 1000;
	tv.tv_usec = (slice % 1000) * 1000;
	fd_set fds;
	FD_ZERO(&fds); FD_SET((SOCKET)fd, &fds);
	int kz = select(0, forWrite ? NULL : &fds, forWrite ? &fds : NULL, NULL, &tv);
	if(kz != 0) return kz;
	remMs -= slice;
    } while(remMs > 0);
    return 0;
}

} // namespace Sockets

#endif // _WIN32

#endif // SOCKET_WIN32_H
