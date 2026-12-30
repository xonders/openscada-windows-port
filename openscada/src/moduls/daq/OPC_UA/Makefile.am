EXTRA_DIST = *.h po/*

if OPC_UAIncl
noinst_LTLIBRARIES = daq_OPC_UA.la
daq_OPC_UA_la_CXXFLAGS = -DMOD_INCL -fpic
daq_OPC_UA_la_LIBTOOLFLAGS = --tag=disable-shared
daq_OPC_UA_la_LDFLAGS = -module
daq_OPC_UA_la_LIBADD  = libOPC_UA/libOPC_UA.la $(LIB_OpenSSL)
else
oscd_modul_LTLIBRARIES = daq_OPC_UA.la
daq_OPC_UA_la_LIBTOOLFLAGS = --tag=disable-static
daq_OPC_UA_la_LDFLAGS = -module -avoid-version $(LIB_MOD_LDFLAGS)
daq_OPC_UA_la_LIBADD  = $(LIB_MOD) libOPC_UA/libOPC_UA.la $(LIB_OpenSSL)
endif

daq_OPC_UA_la_SOURCES = moduls.cpp mod_daq.cpp mod_prt.cpp

I18N_mod = $(oscd_modulpref)OPC_UA
include ../../../../I18N.mk

SUBDIRS = libOPC_UA
