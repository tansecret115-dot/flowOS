# flowOS top-level build. Run through tools/build.sh so object files land on the
# in-project RAM workspace (the bucket mount cannot host compiler output).
CXX      ?= g++
CXXFLAGS ?= -O1 -g0 -std=c++17 -pthread -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers
INCLUDES := -I. -Iholo/include -Isystem-ui/include -Iframework/include -Iapps -Ithird_party -Ithird_party/miniz -Ithird_party
CC       ?= gcc
OBJDIR   ?= build/obj
OUTDIR   ?= build

HOLO_SRC      := $(wildcard holo/src/*.cpp)
SYSTEMUI_SRC  := $(wildcard system-ui/src/*.cpp)
FRAMEWORK_SRC := $(wildcard framework/src/*.cpp)
SERVICE_SRC   := $(wildcard services/*/*.cpp)
APP_SRC       := $(wildcard apps/*.cpp) $(wildcard apps/*/*.cpp)
COMPAT_SRC    := $(wildcard compatibility/apk/*.cpp)
FLOWD_SRC     := $(HOLO_SRC) $(SYSTEMUI_SRC) $(FRAMEWORK_SRC) $(SERVICE_SRC) $(APP_SRC) $(COMPAT_SRC)
FLOWD_OBJ     := $(patsubst %.cpp,$(OBJDIR)/%.o,$(FLOWD_SRC))
MINIZ_SRC     := third_party/miniz/miniz.c third_party/miniz/miniz_tdef.c third_party/miniz/miniz_tinfl.c third_party/miniz/miniz_zip.c
MINIZ_OBJ     := $(patsubst %.c,$(OBJDIR)/%.o,$(MINIZ_SRC))

INSTALLER_SRC := installer/installer.cpp system-ui/src/platform_fb.cpp system-ui/src/virtual_touch.cpp $(HOLO_SRC)
INSTALLER_OBJ := $(patsubst %.cpp,$(OBJDIR)/%.o,$(INSTALLER_SRC))

all: flowd flowos-installer

flowd: $(FLOWD_OBJ) $(MINIZ_OBJ)
	@mkdir -p $(OUTDIR)
	$(CXX) -static -pthread -o $(OUTDIR)/flowd $(FLOWD_OBJ) $(MINIZ_OBJ) -lm

flowos-installer: $(INSTALLER_OBJ)
	@mkdir -p $(OUTDIR)
	$(CXX) -static -pthread -o $(OUTDIR)/flowos-installer $(INSTALLER_OBJ) -lm

$(OBJDIR)/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -o $@ $<

$(OBJDIR)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) -O1 -g0 -w -c -o $@ $<

$(OBJDIR):
	mkdir -p $(OBJDIR) $(OUTDIR)

probe: $(MINIZ_OBJ) $(OBJDIR)/compatibility/apk/apk.o $(OBJDIR)/tools/apk_probe.o
	@mkdir -p $(OUTDIR)
	$(CXX) -static -o $(OUTDIR)/apk-probe $(OBJDIR)/compatibility/apk/apk.o $(OBJDIR)/tools/apk_probe.o $(MINIZ_OBJ) -lm

.PHONY: all clean probe
clean:
	rm -rf $(OBJDIR)/* $(OUTDIR)/*
