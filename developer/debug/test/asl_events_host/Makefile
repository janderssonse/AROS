# Copyright (C) 2026, The AROS Development Team. All rights reserved.

ASL_DIR ?= ../../../../workbench/libs/asl

.PHONY: check check-sanitize
check-sanitize: SAN_FLAGS = -fsanitize=address,undefined -fno-sanitize-recover=undefined
check check-sanitize:
	@set -eu; \
	out=$$(mktemp -d "$${TMPDIR:-/tmp}/asl-events.XXXXXX"); \
	trap 'rm -f "$$out/events.inc" "$$out/test_events"; rmdir "$$out"' 0; \
	sed -n '/^BOOL HandleEvents(/,/^} .*HandleEvents/p' "$(ASL_DIR)/basicfuncs.c" > "$$out/events.inc"; \
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -Wall -Werror -UNDEBUG -I"$$out" \
	    $(LDFLAGS) $(SAN_FLAGS) -o "$$out/test_events" test_events.c; \
	"$$out/test_events"
