# PS4 Pad Tester - build with the OpenOrbis PS4 Toolchain
#   export OO_PS4_TOOLCHAIN=/path/to/OpenOrbis/PS4Toolchain
#   make            -> build/IV0000-PADT00001_00-PADTESTER0000000.pkg

TITLE       := Pad Tester
VERSION     := 1.00
TITLE_ID    := PADT00001
CONTENT_ID  := IV0000-PADT00001_00-PADTESTER0000000

LIBS        := -lc -lkernel -lc++ -lSceVideoOut -lScePad -lSceUserService

TOOLCHAIN   := $(OO_PS4_TOOLCHAIN)
ifeq ($(TOOLCHAIN),)
$(error Set OO_PS4_TOOLCHAIN to your OpenOrbis PS4Toolchain directory)
endif

# Sony system modules are not stored in this repo; they are copied from the toolchain samples.
SAMPLEDIR   := $(TOOLCHAIN)/samples/input
BUILD       := build
OBJDIR      := $(BUILD)/obj
STAGE       := $(BUILD)/stage

SRCS        := src/main.cpp src/openorbis/graphics.cpp
OBJS        := $(patsubst src/%.cpp,$(OBJDIR)/%.o,$(SRCS))

CXXFLAGS    := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables -O2 -c \
               -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -isystem $(TOOLCHAIN)/include/c++/v1
LDFLAGS     := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib $(LIBS) $(TOOLCHAIN)/lib/crt1.o

UNAME_S     := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
  LLVM      ?= $(shell brew --prefix llvm 2>/dev/null)
  LLD       ?= $(shell brew --prefix lld 2>/dev/null)
  CXX       := $(LLVM)/bin/clang++
  LD        := $(LLD)/bin/ld.lld
  BIN       := $(TOOLCHAIN)/bin/macos
  FSELF     := $(BIN)/create-fself-macos
else
  CXX       := clang++
  LD        := ld.lld
  BIN       := $(TOOLCHAIN)/bin/linux
  FSELF     := $(BIN)/create-fself
endif

PKG         := $(BUILD)/$(CONTENT_ID).pkg

all: $(PKG)

$(OBJDIR)/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $<

$(BUILD)/padtester.elf: $(OBJS)
	$(LD) $(OBJS) -o $@ $(LDFLAGS)

$(STAGE)/eboot.bin: $(BUILD)/padtester.elf
	@mkdir -p $(STAGE)
	$(FSELF) -in=$< -out=$(BUILD)/padtester.oelf --eboot "$@" --paid 0x3800000000000011

$(STAGE)/sce_sys/param.sfo: Makefile
	@mkdir -p $(dir $@)
	$(BIN)/PkgTool.Core sfo_new $@
	$(BIN)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(BIN)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(BIN)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(BIN)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(BIN)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(BIN)/PkgTool.Core sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(BIN)/PkgTool.Core sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(BIN)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(BIN)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(BIN)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

$(STAGE)/sce_sys/icon0.png: assets/icon0.png
	@mkdir -p $(dir $@)
	cp $< $@

$(STAGE)/.modules:
	@mkdir -p $(STAGE)/sce_module $(STAGE)/sce_sys/about
	cp $(SAMPLEDIR)/sce_module/* $(STAGE)/sce_module/
	cp $(SAMPLEDIR)/sce_sys/about/right.sprx $(STAGE)/sce_sys/about/
	@touch $@

$(PKG): $(STAGE)/eboot.bin $(STAGE)/sce_sys/param.sfo $(STAGE)/sce_sys/icon0.png $(STAGE)/.modules
	cd $(STAGE) && $(BIN)/create-gp4 -out pkg.gp4 --content-id=$(CONTENT_ID) \
		--files "eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png $$(cd . && ls sce_module/* | tr '\n' ' ')"
	cd $(STAGE) && $(BIN)/PkgTool.Core pkg_build pkg.gp4 $(abspath $(BUILD))

clean:
	rm -rf $(BUILD)

.PHONY: all clean
