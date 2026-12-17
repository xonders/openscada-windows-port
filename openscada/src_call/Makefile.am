bin_PROGRAMS = openscada
openscada_SOURCES = main.cpp
if CoreLibStatic
if OS_WIN32
openscada_LDFLAGS = $(EXTRA_LDFLAGS) -Wl,--export-all-symbols -Wl,--whole-archive,../src/.libs/liboscada.a,--no-whole-archive
openscada_LDADD = ../src/liboscada.la
else
openscada_LDFLAGS = $(EXTRA_LDFLAGS) -rdynamic -Wl,--whole-archive,../src/.libs/liboscada.a,--no-whole-archive ../src/liboscada.la
endif
else
openscada_LDFLAGS = $(EXTRA_LDFLAGS)
openscada_LDADD = ../src/liboscada.la
endif
