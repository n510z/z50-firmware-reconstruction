# Reconstruction project — Nikon Z50 C2.60
# Makefile верхнего уровня. Запускать в Git Bash / MSYS.
#
#   make image        — собрать EG-RECON.BIN ИЗ ИСХОДНИКОВ (ARM GCC)
#   make verify       — доказательство: Unicorn selftest + диффы + QEMU
#   make symbols/import/check/cccheck/srccheck/stats — конвейер Ghidra
#
# Декомпилированное дерево (экспорт Ghidra вашей собственной прошивки) НЕ входит
# в репозиторий: цели конвейера вызывают скрипты из GHIDRA_TOOLS (по умолчанию
# ../z50-firmware-re/z50-ghidra/scripts — репозиторий z50-ghidra; путь переопределяется).

PYTHON  ?= python
CROSS   ?= arm-none-eabi-gcc
N       ?= 500
GHIDRA_TOOLS ?= ../z50-firmware-re/z50-ghidra/scripts

.PHONY: all symbols import check cccheck srccheck elf stats image verify clean docs

all: symbols import check

symbols:
	$(PYTHON) $(GHIDRA_TOOLS)/build_symbols.py

import:
	$(PYTHON) $(GHIDRA_TOOLS)/import_ghidra.py --fresh

check:
	$(PYTHON) $(GHIDRA_TOOLS)/check_tree.py

cccheck:
	$(PYTHON) $(GHIDRA_TOOLS)/cc_check.py --n $(N)

image:
	$(PYTHON) tools/build_image.py

verify: image
	$(PYTHON) tools/verify_recon.py selftest
	$(PYTHON) tools/verify_recon.py diff
	$(PYTHON) tools/verify_recon.py diff-funcs
	$(PYTHON) tools/qemu_recon_evidence.py

srccheck:
	$(PYTHON) $(GHIDRA_TOOLS)/src_check.py

elf:
	@which $(CROSS) >/dev/null 2>&1 || { echo "$(CROSS) не найден — установите GNU Arm Embedded"; exit 2; }
	$(CROSS) -mcpu=cortex-a15 -mthumb -ffreestanding -nostdlib \
		-Iinclude -T platform/linker.ld \
		src/kernel/tk_syscalls.c src/lib/mem.c \
		src/lib/fileapi.c src/drivers/sensor_mode.c \
		src/drivers/resizer.c src/services/ptp_debug.c \
		src/services/movie_rec.c src/services/capture_fsm.c \
		src/boot/boot.c \
		-o build/recon.elf 2>&1 | head -40 || true

stats:
	$(PYTHON) $(GHIDRA_TOOLS)/stats.py

clean:
	rm -rf build
