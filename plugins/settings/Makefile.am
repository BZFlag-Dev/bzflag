lib_LTLIBRARIES = settings.la

settings_la_SOURCES = settings.cpp
settings_la_LDFLAGS = -module -avoid-version -shared

AM_CPPFLAGS = $(CONF_CPPFLAGS) -I$(top_srcdir)/include
AM_CFLAGS = $(CONF_CFLAGS)
AM_CXXFLAGS = $(CONF_CXXFLAGS)

EXTRA_DIST = \
	README.settings.txt

MAINTAINERCLEANFILES =	\
	Makefile.in
