TEST_SOURCES := $(shell find . -name '*.c' | sed 's,^\./,,' | sort)
OS := $(shell uname -s)
OUT_DIRECTORY ?= ../out
OUT_OS := $(shell echo "$(OS)" | tr '[:upper:]' '[:lower:]')
OUT_SUITE := $(shell basename "$$(pwd)")
OUT_PATH = $(OUT_DIRECTORY)/$(OUT_OS)/$(OUT_SUITE)
TEST_RESULTS := $(addprefix $(OUT_PATH)/,$(TEST_SOURCES:.c=.out))
TEST_ERRORS := $(addprefix $(OUT_PATH)/,$(TEST_SOURCES:.c=.err))

OS = $(shell uname -s)

LDFLAGS =
EXTRA_LDFLAGS =

LDFLAGS += -lm
ifneq ($(OS),Minix)
  CFLAGS += -pthread
  LDFLAGS += -lpthread
endif
ifneq ($(OS),Haiku)
ifneq ($(OS),Minix)
ifneq ($(OS),Darwin)
ifneq ($(OS),OpenBSD)
  LDFLAGS += -lrt
endif
endif
endif
endif
ifeq ($(OS),AIX)
  EXTRA_LDFLAGS += -latomic
endif
ifeq ($(OS),Darwin)
  EXTRA_LDFLAGS += -liconv
endif
ifeq ($(OS),Dragonfly)
  EXTRA_LDFLAGS += -lrt -lcrypt
endif
ifeq ($(OS),FreeBSD)
  EXTRA_LDFLAGS += -lstdthreads -lcrypt
endif
ifeq ($(OS),GNU)
  EXTRA_LDFLAGS += -lcrypt -latomic
endif
ifeq ($(OS),Haiku)
  EXTRA_LDFLAGS += -lnetwork -lbsd -latomic
endif
ifeq ($(OS),Linux)
  EXTRA_LDFLAGS += -lcrypt -latomic
endif
ifeq ($(OS),Minix)
  EXTRA_LDFLAGS += -lintl
endif
ifeq ($(OS),NetBSD)
  EXTRA_LDFLAGS += -lintl -lcrypt
endif
ifeq ($(OS),Sortix)
  EXTRA_LDFLAGS += -lintl -liconv
endif
ifeq ($(OS),SunOS)
  LDFLAGS += -lxnet
  EXTRA_LDFLAGS += -lsocket -latomic
endif

.PHONY: all
all: test

.PHONY: test
test: $(TEST_RESULTS)

$(OUT_PATH)/%.out: %.c
	../misc/try-compile.sh "$(CC) $(CFLAGS) $(CPPFLAGS)" $* "$(LDFLAGS)" "$(EXTRA_LDFLAGS)" "$(OS)" "$(OUT_PATH)"

clean:
	rm -f $(TEST_RESULTS)
	rm -f $(TEST_ERRORS)
