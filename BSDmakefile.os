OS_LIST != ls os
SUITE_LIST != cat misc/suites.list

.PHONY: all
all: test

.PHONY: test
test: $(OS_LIST)

.for OS in $(OS_LIST)
.PHONY: $(OS)
$(OS):
	mkdir -p tmp
	rm -rf 'tmp/$(OS)'
	mkdir -p 'tmp/$(OS)'
	cp -R -t 'tmp/$(OS)' -- Makefile BSDmakefile GNUmakefile misc $(SUITE_LIST)
	cd 'tmp/$(OS)' && '../../os/$(OS)'
	mkdir -p out
	rm -rf 'out/$(OS)'
	mv 'tmp/$(OS)/out/'* 'out/$(OS)'
	rm -rf 'tmp/$(OS)'

.PHONY: $(OS)-clean
$(OS)-clean: os/$(OS)
	rm -rf 'out/$(OS)'
.endfor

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
