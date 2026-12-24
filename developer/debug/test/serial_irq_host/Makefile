# Copyright (C) 2026, The AROS Development Team. All rights reserved.

ROOT := ../../../..
SERIAL_DIR ?= $(ROOT)/arch/i386-pc/drivers/serial.hidd

.PHONY: check check-sanitize
check-sanitize: SAN_FLAGS = -fsanitize=address,undefined -fno-sanitize-recover=undefined
check check-sanitize:
	@set -eu; \
	out=$$(mktemp -d "$${TMPDIR:-/tmp}/serial-irq.XXXXXX"); \
	trap 'rm -f "$$out/handler.inc" "$$out/test_irq"; rmdir "$$out"' 0; \
	sed -n '/^static void common_serial_int_handler(/,/^}/p' "$(SERIAL_DIR)/SerialUnitClass.c" > "$$out/handler.inc"; \
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 -Wall -Werror -UNDEBUG -I"$$out" \
	    -idirafter "$(ROOT)/compiler/include" $(LDFLAGS) $(SAN_FLAGS) -o "$$out/test_irq" test_irq.c; \
	"$$out/test_irq"
