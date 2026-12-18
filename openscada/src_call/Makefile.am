if OS_WIN32
WINDRES = windres
bin_PROGRAMS = openscada openscada_con
openscada_SOURCES = main.cpp
openscada_con_SOURCES = main.cpp
CLEANFILES = openscada_res.o
openscada_res.o: $(top_srcdir)/../win32/openscada.rc $(top_srcdir)/../win32/openscada.ico
	$(WINDRES) -I "$(top_srcdir)/../win32" -i "$<" -o "$@"
if CoreLibStatic
openscada_LDFLAGS = $(EXTRA_LDFLAGS) -Wl,--subsystem,windows -Wl,--export-all-symbols -Wl,--whole-archive,../src/.libs/liboscada.a,--no-whole-archive
openscada_LDADD = ../src/liboscada.la openscada_res.o
openscada_con_LDFLAGS = $(EXTRA_LDFLAGS) -Wl,--export-all-symbols -Wl,--whole-archive,../src/.libs/liboscada.a,--no-whole-archive
openscada_con_LDADD = ../src/liboscada.la openscada_res.o
else
openscada_LDFLAGS = $(EXTRA_LDFLAGS) -Wl,--subsystem,windows
openscada_LDADD = ../src/liboscada.la openscada_res.o
openscada_con_LDFLAGS = $(EXTRA_LDFLAGS)
openscada_con_LDADD = ../src/liboscada.la openscada_res.o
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
