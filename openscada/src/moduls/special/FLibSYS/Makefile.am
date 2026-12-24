EXTRA_DIST = *.h po/*
AUTOMAKE_OPTIONS = nostdinc
AM_CPPFLAGS = -I$(top_builddir)/src -I$(top_srcdir)/src

if FLibSYSIncl
noinst_LTLIBRARIES = spec_FLibSYS.la
spec_FLibSYS_la_CXXFLAGS = -DMOD_INCL -fpic
spec_FLibSYS_la_LIBTOOLFLAGS = --tag=disable-shared
spec_FLibSYS_la_LDFLAGS = -module
spec_FLibSYS_la_LIBADD =
else
oscd_modul_LTLIBRARIES = spec_FLibSYS.la
spec_FLibSYS_la_LIBTOOLFLAGS = --tag=disable-static
spec_FLibSYS_la_LDFLAGS = -module -avoid-version $(LIB_MOD_LDFLAGS)
spec_FLibSYS_la_LIBADD = $(LIB_MOD)
endif

spec_FLibSYS_la_SOURCES = statfunc.cpp xmlfnc.cpp varchfnc.cpp io.cpp gd.cpp
spec_FLibSYS_la_LIBADD += $(LIB_FFTW3) $(LIB_OpenSSL)

I18N_mod = $(oscd_modulpref)FLibSYS
include ../../../../I18N.mk
