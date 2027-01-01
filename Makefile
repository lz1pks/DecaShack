# DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
# DecaShack. Linux/MSYS2:  make win  (needs mingw-w64 with the posix thread model and static zlib) ;  make test
TESTS := contacts send wsprnet help olivia wspr clock js8 log shack rtty map spots auto upload https grid cw rigs turbo modes robust app0 app1 app2 app3 fm0 fm1 fm2 fm3 fm4
FT8   := constants crc decode encode ldpc message text
CORE  := snr contacts chart wsprnet help olivia wspr clock js8 embed country stations logbook awards wsjtx lotw spots upload https ftx_auto turbo stork_phy stork_link ftx psk31 rtty cw kenwood rigs
WINSRC:= platform engine levels online clocksync mapwin charts gui
CFLAGS_COMMON := -O2 -Ithird_party/ft8_lib -Ithird_party/mbedtls/include '-DMBEDTLS_CONFIG_FILE="deca_mbedtls_config.h"'
MBSRC := $(notdir $(wildcard third_party/mbedtls/library/*.c))
FTINC := -include third_party/ft8_lib/compat.h
WARN  := -Wall -Wno-misleading-indentation
B32 := build/win32
B64 := build/win64
BXP := build/winxp
BN  := build/native
X32 := i686-w64-mingw32
X64 := x86_64-w64-mingw32
OBJ  = $(CORE:%=$(1)/%.o) $(FT8:%=$(1)/ft_%.o) $(1)/kiss_fft.o $(1)/kiss_fftr.o $(1)/libmb.a
$(B32)/embed.o $(B64)/embed.o $(BN)/embed.o $(BXP)/embed.o: data/js8words.z data/cacert.z data/cty.z data/map.z data/help.txt THIRD-PARTY.txt LICENSE
.PHONY: all win xp test clean $(TESTS:%=test-%)
all: win
win: dist/DecaShack.exe dist/DecaShack-x64.exe
xp: dist/DecaShack-XP.exe
WDEF := -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 -D__USE_MINGW_ANSI_STDIO=1
# 32-bit build: SSE2 only, so it runs on any CPU that can run Windows 7
CF32 := $(CFLAGS_COMMON) $(WDEF) -march=pentium4 -mtune=core2 -mfpmath=sse -mstackrealign
# Windows XP SP3: no function newer than XP, see core/xp.cpp and tests/xp_imports.py
CFXP := $(CFLAGS_COMMON) -DDECA_XP -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -D__USE_MINGW_ANSI_STDIO=1 -march=pentium4 -mtune=pentium-m -mfpmath=sse -mstackrealign
CF64 := $(CFLAGS_COMMON) $(WDEF) -march=x86-64 -mtune=core2
LW := -municode -mwindows -static -s -lz -lwinmm -lcomctl32 -lcomdlg32 -lshell32 -lole32 -lgdi32 -luuid -lws2_32 -lbcrypt -lcrypt32
define RULES
$(1)/%.o: core/%.cpp core/*.h ; @mkdir -p $(1) ; $(2)g++$(4) -std=gnu++17 $(3) $(WARN) -c $$< -o $$@
$(1)/%.o: win/%.cpp win/app.h win/levels.h win/mapwin.h win/charts.h win/version.h core/*.h ; @mkdir -p $(1) ; $(2)g++$(4) -std=gnu++17 $(3) $(WARN) -c $$< -o $$@
$(1)/ft_%.o: third_party/ft8_lib/ft8/%.c ; @mkdir -p $(1) ; $(2)gcc$(4) $(3) $(FTINC) -c $$< -o $$@
$(1)/%.o: third_party/ft8_lib/fft/%.c ; @mkdir -p $(1) ; $(2)gcc$(4) $(3) $(FTINC) -c $$< -o $$@
$(1)/mb/%.o: third_party/mbedtls/library/%.c third_party/mbedtls/include/deca_mbedtls_config.h ; @mkdir -p $(1)/mb ; $(2)gcc$(4) $(3) -Ithird_party/mbedtls/library -c $$< -o $$@
$(1)/libmb.a: $(MBSRC:%.c=$(1)/mb/%.o) ; @rm -f $$@ ; $(2)ar rcs $$@ $$^
endef
$(eval $(call RULES,$(B32),$(X32)-,$(CF32),-posix))
$(eval $(call RULES,$(B64),$(X64)-,$(CF64),-posix))
$(eval $(call RULES,$(BXP),$(X32)-,$(CFXP),-posix))
$(eval $(call RULES,$(BN),,$(CFLAGS_COMMON) -pthread,))
$(B32)/res.o: win/app.rc win/version.h win/app.manifest win/icon.ico ; $(X32)-windres -Iwin $< -o $@
$(B64)/res.o: win/app.rc win/version.h win/app.manifest win/icon.ico ; $(X64)-windres -Iwin $< -o $@
$(BXP)/res.o: win/app.rc win/version.h win/app-xp.manifest win/icon.ico ; $(X32)-windres -DDECA_XP -Iwin $< -o $@
dist/DecaShack-XP.exe: $(call OBJ,$(BXP)) $(WINSRC:%=$(BXP)/%.o) $(BXP)/xp.o $(BXP)/res.o ; @mkdir -p dist ; $(X32)-g++-posix -o $@ $^ $(filter-out -lbcrypt,$(LW))
dist/DecaShack.exe: $(call OBJ,$(B32)) $(WINSRC:%=$(B32)/%.o) $(B32)/res.o ; @mkdir -p dist ; $(X32)-g++-posix -o $@ $^ $(LW)
dist/DecaShack-x64.exe: $(call OBJ,$(B64)) $(WINSRC:%=$(B64)/%.o) $(B64)/res.o ; @mkdir -p dist ; $(X64)-g++-posix -o $@ $^ $(LW)
$(BN)/%: tools/%.cpp $(call OBJ,$(BN)) core/channel.h ; g++ -std=gnu++17 $(CFLAGS_COMMON) $(WARN) -pthread -o $@ $< $(call OBJ,$(BN)) -lz
$(BN)/%: tests/%.cpp $(call OBJ,$(BN)) core/channel.h ; g++ -std=gnu++17 $(CFLAGS_COMMON) $(WARN) -pthread -o $@ $< $(call OBJ,$(BN)) -lz
test: $(TESTS:%=test-%)
	@echo ALL TESTS PASSED
test-contacts test-send test-wsprnet test-help test-olivia test-wspr test-clock test-js8 test-log test-rtty test-map test-spots test-auto test-upload test-grid test-cw test-rigs test-turbo test-modes test-robust: test-%: $(BN)/t_% ; $(BN)/t_$*
test-shack: $(BN)/t_shack ; $(BN)/t_shack && if command -v python3 >/dev/null ; then python3 tests/t_wsjtx.py $(BN)/t_shack ; else echo WSJT-X TEST SKIPPED: needs python3 ; fi
test-https: $(BN)/t_https ; if command -v python3 >/dev/null && command -v openssl >/dev/null ; then python3 tests/https_server.py $(BN)/t_https $(BN) ; else echo HTTPS TEST SKIPPED: needs python3 and openssl ; fi
# Stork FM, narrow and wide, over a simulated FM radio path
test-fm0 test-fm1 test-fm2 test-fm3 test-fm4: test-%: $(BN)/fm_sim ; if command -v python3 >/dev/null ; then python3 tests/t_fm.py $(BN)/fm_sim $* ; else echo FM TEST SKIPPED: needs python3 ; fi
test-app0: $(BN)/link_sim ; $(BN)/link_sim app 0 15 > $(BN)/app0.log ; r=$$? ; tail -1 $(BN)/app0.log ; exit $$r
test-app1: $(BN)/link_sim ; $(BN)/link_sim app 1 5 > $(BN)/app1.log ; r=$$? ; tail -1 $(BN)/app1.log ; exit $$r
test-app2: $(BN)/link_sim ; $(BN)/link_sim app 2 12 > $(BN)/app2.log ; r=$$? ; tail -1 $(BN)/app2.log ; exit $$r
test-app3: $(BN)/link_sim ; $(BN)/link_sim app 3 0 > $(BN)/app3.log ; r=$$? ; tail -1 $(BN)/app3.log ; exit $$r
# needs Wine
test-levels: ; @mkdir -p $(BN) ; $(X32)-g++-posix -std=gnu++17 -O1 -Wall -Wno-misleading-indentation -Wno-non-virtual-dtor -Wno-delete-non-virtual-dtor $(WDEF) tests/t_levels.cpp -o $(BN)/t_levels.exe -static -lole32 -lwinmm -luuid && wine $(BN)/t_levels.exe
clean: ; rm -rf build dist
.SECONDARY:
