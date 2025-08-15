POSIX_HTML=../susv5-html
HEADERS=$(basename $(notdir $(wildcard $(POSIX_HTML)/basedefs/*.h.html)))

include: $(HEADERS)

../susv5.tgz:
	wget https://pubs.opengroup.org/onlinepubs/9799919799.2024edition/download/susv5.tgz -O ../susv5.tgz

../susv5-html: ../susv5.tgz
	echo "11c7ee3e98febe3d58d03a02885d0fab9a3564d06a9b02742d9d138ae341a957  ../susv5.tgz" | sha256sum -c
	tar -xzf ../susv5.tgz -C ..

%.h: $(POSIX_HTML)/basedefs/%.h.html posix-parse
	./posix-parse $< > $@
