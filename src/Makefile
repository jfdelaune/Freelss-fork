# FreeLSS - build for Raspberry Pi OS (Bookworm / Trixie)
#
#   make            Build with the libcamera camera
#   make MOCK=1     Build without camera/GPIO hardware (development on a PC)

CXX      ?= g++
PKG_CONFIG ?= pkg-config

PKGS      = libmicrohttpd libpng libjpeg eigen3 libcrypto
ifeq ($(MOCK),1)
DEFINES   = -DMOCK
else
PKGS     += libcamera
endif

CXXFLAGS ?= -O2
CXXFLAGS += -std=c++20 -Wall -fexceptions -fopenmp -pthread $(DEFINES) \
            $(shell $(PKG_CONFIG) --cflags $(PKGS))
LDLIBS   += $(shell $(PKG_CONFIG) --libs $(PKGS)) -fopenmp -pthread

SOURCES  = $(filter-out WebAssets.cpp, $(wildcard *.cpp)) WebAssets.cpp
ifeq ($(MOCK),1)
SOURCES := $(filter-out LibcameraCamera.cpp, $(SOURCES))
endif
OBJECTS  = $(SOURCES:.cpp=.o)
DEPS     = $(OBJECTS:.o=.d)

WEB_FILES = $(shell find ../web -type f)

all: freelss

freelss: $(OBJECTS)
	$(CXX) $(OBJECTS) -o $@ $(LDLIBS)

%.o: %.cpp
	$(CXX) -c $(CXXFLAGS) -MMD -MP $< -o $@

WebAssets.cpp: $(WEB_FILES) ../tools/embed_assets.py
	python3 ../tools/embed_assets.py ../web $@

-include $(DEPS)

clean:
	rm -f *.o *.d *.gch freelss WebAssets.cpp

.PHONY: all clean
