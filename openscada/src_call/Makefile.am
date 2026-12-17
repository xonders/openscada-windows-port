if OS_WIN32
bin_PROGRAMS = openscada openscada_con
openscada_SOURCES = main.cpp
openscada_con_SOURCES = main.cpp
if CoreLibStatic
openscada_LDFLAGS = $(EXTRA_LDFLAGS) -Wl,--subsystem,windows -Wl,--export-all-symbols -Wl,--whole-archive,../src/.libs/liboscada.a,--no-whole-archive
openscada_LDADD = ../src/liboscada.la
openscada_con_LDFLAGS = $(EXTRA_LDFLAGS) -Wl,--export-all-symbols -Wl,--whole-archive,../src/.libs/liboscada.a,--no-whole-archive
openscada_con_LDADD = ../src/liboscada.la
else
openscada_LDFLAGS = $(EXTRA_LDFLAGS) -Wl,--subsystem,windows
openscada_LDADD = ../src/liboscada.la
openscada_con_LDFLAGS = $(EXTRA_LDFLAGS)
openscada_con_LDADD = ../src/liboscada.la
endif
else
bin_PROGRAMS = openscada
openscada_SOURCES = main.cpp
if CoreLibStatic
openscada_LDFLAGS = $(EXTRA_LDFLAGS) -rdynamic -Wl,--whole-archive,../src/.libs/liboscada.a,--no-whole-archive ../src/liboscada.la
else
openscada_LDFLAGS = $(EXTRA_LDFLAGS)
openscada_LDADD = ../src/liboscada.la
endif
endif
