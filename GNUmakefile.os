OS_LIST := $(shell ls os)
SUITE_LIST := $(shell cat misc/suites.list)

.PHONY: all
all: test

.PHONY: test
test: $(OS_LIST)

%: os/%
	mkdir -p tmp
	rm -rf 'tmp/$*'
	mkdir -p 'tmp/$*'
	cp -R -t 'tmp/$*' -- Makefile BSDmakefile GNUmakefile misc $(SUITE_LIST)
	cd 'tmp/$*' && '../../os/$*'
	mkdir -p out
	rm -rf 'out/$*'
	mv 'tmp/$*/out/'* 'out/$*'
	rm -rf 'tmp/$*'

%-clean: os/%
	rm -rf 'out/$*'

.PHONY: clean
clean:
	rm -rf out
	rm -rf html
	rm -rf tmp

.PHONY: distclean
distclean: clean

.PHONY: html
html: test
	misc/html.sh --enable-legend --html-directory=html --os-list "$(OS_LIST)" --suite-list "$(SUITE_LIST)"
