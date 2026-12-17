# Upstream selects and generates the machine, Z80, peripheral and ALSA objects.
include Makefile

.PHONY: generated
generated: $(BUILT_SOURCES)

libfuse-core.a: $(fuse_OBJECTS) $(fuse_DEPENDENCIES)
	$(AR) rcs $@ $^
