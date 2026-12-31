EXTRA_DIST = *.h po/*

if SystemIncl
noinst_LTLIBRARIES = daq_System.la
daq_System_la_CXXFLAGS = -DMOD_INCL -fpic
daq_System_la_LIBTOOLFLAGS = --tag=disable-shared
daq_System_la_LDFLAGS = -module
daq_System_la_LIBADD  = $(LIB_SENSORS)
else
oscd_modul_LTLIBRARIES = daq_System.la
daq_System_la_CXXFLAGS =
daq_System_la_LIBTOOLFLAGS = --tag=disable-static
daq_System_la_LDFLAGS = -module -avoid-version $(LIB_MOD_LDFLAGS)
daq_System_la_LIBADD  = $(LIB_MOD) $(LIB_SENSORS)
endif

if OS_WIN32
daq_System_la_LIBADD += -liphlpapi -lpsapi -lpowrprof -ladvapi32
endif

daq_System_la_SOURCES = os_contr.cpp da.cpp da_cpu.cpp da_mem.cpp da_uptime.cpp da_hddtemp.cpp da_sensors.cpp da_smart.cpp da_hddstat.cpp \
    da_netstat.cpp da_ups.cpp da_fs.cpp da_qsensor.cpp da_power.cpp da_proc.cpp

I18N_mod = $(oscd_modulpref)System
include ../../../../I18N.mk
