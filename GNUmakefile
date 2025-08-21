SUITE_LIST = $(shell cat misc/suites.list)
OS := $(shell uname -s)
OUT_DIRECTORY ?= out
OUT_OS := $(shell echo "$(OS)" | tr '[:upper:]' '[:lower:]')
OUT_PATH = $(OUT_DIRECTORY)/$(OUT_OS)

.PHONY: all
all: $(SUITE_LIST:=-all)

%-all: %/Makefile
	$(MAKE) -C $*

$(OUT_PATH)/uname.out:
	mkdir -p $(OUT_PATH)
	uname -srm > $(OUT_PATH)/uname.out

.PHONY: clean
test: $(OUT_PATH)/uname.out $(SUITE_LIST:=-test)

%-test: %/Makefile
	$(MAKE) -C $* test

.PHONY: clean
clean: $(SUITE_LIST:=-clean) 
	rm -rf tmp

.PHONY: clean-html
clean-html:
	rm -rf html

%-clean: %/Makefile
	$(MAKE) -C $* clean

.PHONY: clean-test
clean-test: clean
	rm -rf $(OUT_DIRECTORY)

%-clean-test: %/Makefile
	$(MAKE) -C $* clean-test

.PHONY: clean-susv5
clean-susv5:
	rm -rf susv5.tgz susv5-html

.PHONY: distclean
distclean: clean clean-test clean-html posix-parse-clean clean-susv5

.PHONY: html
html: test
	misc/html.sh --enable-legend --html-directory=html --suite-list "$(SUITE_LIST)"
