# tam-clif: a terminal e-mail client for Tamlinux.
# Plain Make; no other build system.
#
#   make            build build/tam-clif
#   make check      run the plain-build tests
#   make test       run the tests on plain and ASan/UBSan builds
#   make install    install to PREFIX (default $HOME/.local)
#   make uninstall  remove what install put there
#   make clean      remove build/

LUA ?= lua5.5
TIMING ?= 1
export TIMING

# For tests/sync.sh, which is skipped when this is not found.
MBSYNC ?= mbsync

# The timer needs Lua 5.5 with the bit and ffi modules that tam-moon installs.
# Without them, or with "make MAKE_TIMER=", the same stages run without
# progress lines, times, stall checks or the block on sudo and pkexec in tests.
ifneq ($(origin MAKE_TIMER),command line)
MAKE_TIMER  := $(LUA) $(CURDIR)/tools/make-timer.lua
ifneq ($(shell TAM_MAKE_STAGE_WAIT_FILE= $(MAKE_TIMER) wait true >/dev/null 2>&1 && echo yes),yes)
MAKE_TIMER  :=
ifeq ($(MAKELEVEL),0)
$(warning no timing, stall checks or root block: $(LUA) cannot load bit and ffi; install tam-moon)
endif
endif
endif
RUN_SESSION  = $(if $(MAKE_TIMER),$(MAKE_TIMER) session,sh -c 'shift; exec "$$@"' _)
RUN_STAGE    = $(if $(MAKE_TIMER),$(MAKE_TIMER) run,sh -c 'shift; exec "$$@"' _)
RUN_EACH     = $(if $(MAKE_TIMER),$(MAKE_TIMER) each,sh -c 'shift; for c; do sh -c "$$c" || exit 1; done' _)
# Build stages use every CPU, or share the jobs of an outer "make -j".
JOBS        ?= $(shell nproc)
PAR          = $(if $(findstring jobserver,$(MAKEFLAGS)),,-j$(JOBS))

PREFIX ?= $(HOME)/.local
BINDIR ?= $(PREFIX)/bin
B ?= build
SANITIZED ?= 0
PKG_CONFIG ?= pkg-config
VERSION := $(shell tr -d '[:space:]' < VERSION)

# libtam and libtam-tui, linked statically (libtam ships archives).
# 0.64.1 or later: the shared Guide and TUI.
LIBTAM_MIN = 0.64.1
# Where libtam is: LIBTAM_PREFIX when you name it, then PKG_CONFIG_PATH, then
# the development install in ~/.local.
ifneq ($(LIBTAM_PREFIX),)
ifeq ($(wildcard $(LIBTAM_PREFIX)/lib/pkgconfig/libtam.pc),)
$(error LIBTAM_PREFIX=$(LIBTAM_PREFIX) has no lib/pkgconfig/libtam.pc)
endif
endif
export PKG_CONFIG_PATH := $(if $(LIBTAM_PREFIX),$(LIBTAM_PREFIX)/lib/pkgconfig:)$(if $(PKG_CONFIG_PATH),$(PKG_CONFIG_PATH):)$(HOME)/.local/lib/pkgconfig
ifeq ($(filter clean _clean uninstall _uninstall,$(MAKECMDGOALS)),)
LIBTAM_OK := $(shell $(PKG_CONFIG) --atleast-version=$(LIBTAM_MIN) libtam-tui 2>/dev/null && echo yes)
ifeq ($(LIBTAM_OK),)
$(error tam-clif needs libtam $(LIBTAM_MIN) or later with libtam-tui; install it, or add its pkg-config directory to PKG_CONFIG_PATH)
endif
LIBTAM_CFLAGS := $(shell $(PKG_CONFIG) --cflags libtam-tui)
LIBTAM_LIBS := $(shell $(PKG_CONFIG) --libs libtam-tui)
# Relink when an installed static library changes.
LIBTAM_ARCHIVES := $(shell $(PKG_CONFIG) --variable=archives libtam-tui)
endif

CFLAGS ?= -O2 -g
override CFLAGS += -std=c17 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wvla \
	-D_DEFAULT_SOURCE -D_POSIX_C_SOURCE=200809L -DTAM_CLIF_VERSION='"$(VERSION)"' \
	-Isrc $(LIBTAM_CFLAGS) -ffile-prefix-map=$(CURDIR)=. -MMD -MP

CORE_SRCS = src/accounts.c src/actions.c src/attach.c src/binds.c src/compose.c src/config.c src/draft.c src/filter.c \
	src/header.c src/intent.c src/layout.c src/maildir.c src/mime.c \
	src/raw.c src/search.c src/session.c src/sidebar.c src/state.c \
	src/sync.c src/text.c src/thread.c src/ui.c src/view.c
CORE_OBJS = $(patsubst src/%.c,$(B)/%.o,$(CORE_SRCS))
MAIN_OBJ = $(B)/main.o
TEST_NAMES = test_actions test_attach test_compose test_config test_draft test_filter test_header test_intent \
	test_layout test_mail_server test_maildir test_mime test_raw test_search test_session \
	test_sidebar test_state test_text test_thread test_ui test_version test_view test_xoauth2
TEST_BINS = $(addprefix $(B)/tests/,$(TEST_NAMES))

# The mail timer, and a copy with a 200 ms "minute" for tests/fetch.sh.
FETCH = $(B)/tam-clif-fetch
FETCH_FAST = $(B)/tests/fetch-fast

# Lets mbsync sign in with an OAuth2 token. mbsync loads it, so it is always
# a plain build, links only libc and exports one name.
PLUGIN = $(B)/libtam-xoauth2.so
PLUGIN_CFLAGS ?= -O2 -g
PLUGINDIR = $(PREFIX)/lib/tam-clif/sasl2

# A made-up IMAP and SMTP server for tests. Never installed.
MAIL_SERVER = $(B)/tests/mail-server
MAIL_SERVER_OBJS = $(patsubst tests/mail-server/%.c,$(B)/mail-server/%.o,\
	$(wildcard tests/mail-server/*.c))

.PHONY: all _all check _check test _test sanitize _sanitize install _install uninstall _uninstall clean _clean

STAGE_TAG = $(if $(filter 1,$(SANITIZED)), (ASan/UBSan),)

all:
	+@$(RUN_SESSION) "tam-clif: all" $(MAKE) --no-print-directory _all

_all:
	@$(RUN_STAGE) "Build tam-clif" $(MAKE) $(PAR) --no-print-directory $(B)/tam-clif $(FETCH) $(PLUGIN)

# These five print the version.
$(addprefix $(B)/,main.o layout.o session.o ui.o fetch.o): VERSION

$(B)/%.o: src/%.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(B)/tam-clif: $(MAIN_OBJ) $(CORE_OBJS) $(LIBTAM_ARCHIVES)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(MAIN_OBJ) $(CORE_OBJS) $(LIBTAM_LIBS)

$(FETCH): $(B)/fetch.o $(LIBTAM_ARCHIVES)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LIBTAM_LIBS)

$(PLUGIN): src/xoauth2.c src/sasl_abi.h Makefile
	@mkdir -p $(@D)
	$(CC) $(PLUGIN_CFLAGS) -std=c17 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wvla \
		-fPIC -fvisibility=hidden -ffile-prefix-map=$(CURDIR)=. -shared -o $@ $<

$(B)/tests/test_xoauth2: src/xoauth2.c src/sasl_abi.h

$(FETCH_FAST): src/fetch.c Makefile VERSION $(LIBTAM_ARCHIVES)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -DFETCH_MINUTE_MS=200 $(LDFLAGS) -o $@ $< $(LIBTAM_LIBS)

$(B)/tests/%: tests/%.c $(CORE_OBJS) $(LIBTAM_ARCHIVES) Makefile VERSION
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(CORE_OBJS) $(LIBTAM_LIBS)

$(B)/mail-server/%.o: tests/mail-server/%.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(MAIL_SERVER): $(MAIL_SERVER_OBJS) $(LIBTAM_ARCHIVES)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(MAIL_SERVER_OBJS) $(LIBTAM_LIBS)

# Run every test against the build in $(B).
check:
	+@$(RUN_SESSION) "tam-clif: check" $(MAKE) --no-print-directory _check

_check:
	@$(RUN_STAGE) "Build tam-clif$(STAGE_TAG)" $(MAKE) $(PAR) --no-print-directory $(B)/tam-clif $(FETCH) $(PLUGIN)
	@$(RUN_STAGE) "Build unit tests$(STAGE_TAG)" $(MAKE) $(PAR) --no-print-directory $(TEST_BINS) $(MAIL_SERVER) $(FETCH_FAST)
	@$(RUN_EACH) "Unit tests$(STAGE_TAG)" $(TEST_BINS)
	@$(RUN_STAGE) "CLI tests$(STAGE_TAG)" sh tests/cli.sh "$(B)/tam-clif" "$(VERSION)" "$(SANITIZED)"
	@$(RUN_STAGE) "Download-only sync$(STAGE_TAG)" sh tests/sync.sh $(MAIL_SERVER) "$(MBSYNC)" $(FETCH) $(PLUGIN)
	@$(RUN_STAGE) "Mail timer$(STAGE_TAG)" sh tests/fetch.sh $(FETCH) $(FETCH_FAST)
	@$(RUN_STAGE) "Background work$(STAGE_TAG)" $(MAKE) --no-print-directory $(B)/tests/test_async
	@$(RUN_STAGE) "Keys during background work$(STAGE_TAG)" $(B)/tests/test_async $(B)
ifneq ($(SANITIZED),1)
	@$(RUN_STAGE) "readelf regression" sh tests/readelf_regression.sh "$(B)/tam-clif" "$(VERSION)"
endif

test:
	+@$(RUN_SESSION) "tam-clif: test" $(MAKE) --no-print-directory _test

_test: _check _sanitize

SAN = $(B)/sanitize
sanitize:
	+@$(RUN_SESSION) "tam-clif: sanitize" $(MAKE) --no-print-directory _sanitize

_sanitize:
	+@$(MAKE) --no-print-directory B=$(SAN) SANITIZED=1 \
		CFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" \
		LDFLAGS="-fsanitize=address,undefined" _check

install:
	+@$(RUN_SESSION) "tam-clif: install" $(MAKE) --no-print-directory _install

_install:
	@$(RUN_STAGE) "Build tam-clif" $(MAKE) $(PAR) --no-print-directory $(B)/tam-clif $(FETCH) $(PLUGIN)
	@$(RUN_STAGE) "Install tam-clif" install -Dm755 $(B)/tam-clif $(DESTDIR)$(BINDIR)/tam-clif
	@$(RUN_STAGE) "Install tam-clif-fetch" install -Dm755 $(FETCH) $(DESTDIR)$(BINDIR)/tam-clif-fetch
	@$(RUN_STAGE) "Install the mail sign-in plug-in" install -Dm755 $(PLUGIN) $(DESTDIR)$(PLUGINDIR)/libtam-xoauth2.so

uninstall:
	+@$(RUN_SESSION) "tam-clif: uninstall" $(MAKE) --no-print-directory _uninstall

_uninstall:
	@$(RUN_STAGE) "Uninstall tam-clif" rm -f $(DESTDIR)$(BINDIR)/tam-clif $(DESTDIR)$(BINDIR)/tam-clif-fetch $(DESTDIR)$(PLUGINDIR)/libtam-xoauth2.so

clean:
	+@$(RUN_SESSION) "tam-clif: clean" $(MAKE) --no-print-directory _clean

_clean:
	@$(RUN_STAGE) "Remove build output" rm -rf $(B)

-include $(MAIN_OBJ:.o=.d) $(B)/fetch.d $(CORE_OBJS:.o=.d) $(MAIL_SERVER_OBJS:.o=.d) $(addsuffix .d,$(TEST_BINS))
