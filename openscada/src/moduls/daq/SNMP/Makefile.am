EXTRA_DIST = *.h po/*

oscd_modul_LTLIBRARIES = daq_SNMP.la
daq_SNMP_la_LDFLAGS = -module -avoid-version $(LIB_MOD_LDFLAGS)
daq_SNMP_la_SOURCES = snmp_client.cpp
if OS_WIN32
daq_SNMP_la_LIBADD  = $(LIB_MOD)
daq_SNMP_la_LDFLAGS += -Wl,-Bstatic -Wl,-lnetsnmp -Wl,-Bdynamic -Wl,-lcrypto -Wl,-lregex -Wl,-lws2_32 -Wl,-liphlpapi -Wl,-ladvapi32 -Wl,-lpthread -Wl,-lmingwex -Wl,-lmsvcrt -Wl,-lkernel32
else
daq_SNMP_la_LIBADD  = $(LIB_MOD) -lnetsnmp -lcrypto
endif
daq_SNMP_la_LIBTOOLFLAGS = --tag=disable-static

I18N_mod = $(oscd_modulpref)SNMP
include ../../../../I18N.mk
