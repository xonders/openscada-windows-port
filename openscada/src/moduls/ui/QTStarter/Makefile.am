if QTStarterIncl
noinst_LTLIBRARIES = ui_QTStarter.la
ui_QTStarter_la_CXXFLAGS = -DMOD_INCL -fpic
ui_QTStarter_la_LIBTOOLFLAGS = --tag=disable-shared
ui_QTStarter_la_LDFLAGS = -module
ui_QTStarter_la_LIBADD =
else
oscd_modul_LTLIBRARIES = ui_QTStarter.la
ui_QTStarter_la_CXXFLAGS =
ui_QTStarter_la_LIBTOOLFLAGS = --tag=disable-static
ui_QTStarter_la_LDFLAGS = -module -avoid-version $(LIB_MOD_LDFLAGS)
ui_QTStarter_la_LIBADD = $(LIB_MOD)
endif

ui_QTStarter_la_CXXFLAGS += $(QtGui_CFLAGS) $(QtSensors_CFLAGS)
ui_QTStarter_la_LIBADD += $(QtGui_LIBS) $(QtSensors_LIBS)
ui_QTStarter_la_SOURCES = tuimod.cpp moc_tuimod.cpp qrc_qtstarter.cpp lib_qtgen.cpp moc_lib_qtgen.cpp
ui_QTStarter_la_DIST = tuimod.cpp lib_qtgen.cpp qtstarter.qrc


qrc_qtstarter.cpp: qtstarter.qrc
	$(Qt_RCC) -name QTStarter $< -o $@
moc_tuimod.cpp: tuimod.h
	$(Qt_MOC) $< > $@
moc_lib_qtgen.cpp: lib_qtgen.h
	$(Qt_MOC) $< > $@

I18N_mod = $(oscd_modulpref)QTStarter
include ../../../../I18N.mk

clean-local:
	rm -f qrc_qtstarter.cpp moc_tuimod.cpp moc_lib_qtgen.cpp

EXTRA_DIST = *.h qtstarter.qrc images/* po/*
DISTFILES = $(DIST_COMMON) $(ui_QTStarter_la_DIST) $(EXTRA_DIST)
