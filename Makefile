# tam-clif: a terminal e-mail client for Tamlinux.
# Plain Make; no other build system.
#
#   make            build build/tam-clif
#   make check      run the plain-build tests
#   make test       run the tests on plain and ASan/UBSan builds
#   make install    install to PREFIX (default $HOME/.local)
#   make uninstall  remove what install put there
#   make clean      remove build/

PREFIX ?= $(HOME)/.local
BINDIR ?= $(PREFIX)/bin
B ?= build
SANITIZED ?= 0
PKG_CONFIG ?= pkg-config
VERSION := $(shell tr -d '[:space:]' < VERSION)

# libtam, linked statically (it ships libtam.a). 0.15.0 or later:
# from that version tam.h leaves feature macros to the program.
LIBTAM_MIN = 0.20.7
export PKG_CONFIG_PATH := $(HOME)/.local/lib/pkgconfig$(if $(PKG_CONFIG_PATH),:$(PKG_CONFIG_PATH))
ifeq ($(filter clean uninstall,$(MAKECMDGOALS)),)
LIBTAM_OK := $(shell $(PKG_CONFIG) --atleast-version=$(LIBTAM_MIN) libtam 2>/dev/null && echo yes)
ifeq ($(LIBTAM_OK),)
$(error tam-clif needs libtam $(LIBTAM_MIN) or later; install it, or add its pkg-config directory to PKG_CONFIG_PATH)
endif
LIBTAM_CFLAGS := $(shell $(PKG_CONFIG) --cflags libtam)
LIBTAM_LIBS := $(shell $(PKG_CONFIG) --libs libtam)
endif

CFLAGS ?= -O2 -g
override CFLAGS += -std=c17 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wvla \
	-D_DEFAULT_SOURCE -DTAM_CLIF_VERSION='"$(VERSION)"' \
	-Isrc $(LIBTAM_CFLAGS) -ffile-prefix-map=$(CURDIR)=. -MMD -MP

CORE_SRCS = src/accounts.c src/actions.c src/attach.c src/compose.c src/config.c src/draft.c src/filter.c \
	src/header.c src/intent.c src/layout.c src/maildir.c src/mime.c \
	src/raw.c src/search.c src/session.c src/sidebar.c src/state.c \
	src/text.c src/thread.c src/view.c
CORE_OBJS = $(patsubst src/%.c,$(B)/%.o,$(CORE_SRCS))
MAIN_OBJ = $(B)/main.o
TEST_NAMES = test_actions test_attach test_compose test_config test_draft test_filter test_header test_intent \
	test_layout test_maildir test_mime test_raw test_search test_session \
	test_sidebar test_state test_text test_thread test_version test_view
TEST_BINS = $(addprefix $(B)/tests/,$(TEST_NAMES))

.PHONY: all check test sanitize install uninstall clean

all: $(B)/tam-clif

$(B)/%.o: src/%.c VERSION Makefile
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(B)/tam-clif: $(MAIN_OBJ) $(CORE_OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(MAIN_OBJ) $(CORE_OBJS) $(LIBTAM_LIBS)

$(B)/tests/%: tests/%.c $(CORE_OBJS) Makefile VERSION
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(CORE_OBJS) $(LIBTAM_LIBS)

# Run every test against the build in $(B).
check: $(B)/tam-clif $(TEST_BINS)
	@for t in $(TEST_BINS); do echo "Running $$t"; "$$t" || exit 1; done
	@sh tests/cli.sh "$(B)/tam-clif" "$(VERSION)" "$(SANITIZED)"

test: check sanitize

SAN = $(B)/sanitize
sanitize:
	$(MAKE) B=$(SAN) SANITIZED=1 \
		CFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" \
		LDFLAGS="-fsanitize=address,undefined" check

install: $(B)/tam-clif
	install -Dm755 $(B)/tam-clif $(DESTDIR)$(BINDIR)/tam-clif

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/tam-clif

clean:
	rm -rf $(B)

-include $(MAIN_OBJ:.o=.d) $(CORE_OBJS:.o=.d) $(addsuffix .d,$(TEST_BINS))
