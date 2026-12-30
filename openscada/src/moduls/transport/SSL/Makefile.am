EXTRA_DIST = *.h po/*

if SSLIncl
noinst_LTLIBRARIES = tr_SSL.la
tr_SSL_la_CXXFLAGS = -DMOD_INCL -fpic
tr_SSL_la_LIBTOOLFLAGS = --tag=disable-shared
tr_SSL_la_LDFLAGS = -module
tr_SSL_la_LIBADD  = $(LIB_OpenSSL)
else
oscd_modul_LTLIBRARIES = tr_SSL.la
tr_SSL_la_LIBTOOLFLAGS = --tag=disable-static
tr_SSL_la_LDFLAGS = -module -avoid-version $(LIB_MOD_LDFLAGS)
tr_SSL_la_LIBADD  = $(LIB_MOD) $(LIB_OpenSSL)
endif

if OS_WIN32
tr_SSL_la_LIBADD += -lws2_32
endif

tr_SSL_la_SOURCES = modssl.cpp

I18N_mod = $(oscd_modulpref)SSL
include ../../../../I18N.mk
