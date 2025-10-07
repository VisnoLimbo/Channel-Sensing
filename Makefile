CONTIKI_PROJECT = channel
all: $(CONTIKI_PROJECT)

PROJECT_SOURCEFILES += channel.c

CONTIKI = ../..
include $(CONTIKI)/Makefile.include
