# Fortress2 Blue Arcade — Game Boy Advance port
CROSS   ?= arm-none-eabi-
CC      := $(CROSS)gcc
OBJCOPY := $(CROSS)objcopy
PYTHON  ?= python3
CFLAGS  := -mcpu=arm7tdmi -marm -O2 -Wall -Wextra -Wno-unused-function -ffreestanding -fno-pic -fno-pie -fno-stack-protector -fno-builtin -Isrc
LDFLAGS := -T linker.ld -nostdlib -nostartfiles -Wl,--gc-sections
OBJS    := build/crt0.o build/assets.o build/gfx.o build/main.o
ROM     := dist/Fortress2BlueArcade.gba

all: $(ROM)
build dist:
	@mkdir -p $@
build/crt0.o: src/crt0.s | build
	$(CC) $(CFLAGS) -c $< -o $@
build/assets.o: src/assets.S $(wildcard assets/*.bin) | build
	$(CC) $(CFLAGS) -c $< -o $@
build/gfx.o: src/gfx.c src/gfx.h src/gba.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/main.o: src/main.c src/gfx.h src/gba.h src/stage_meta.h src/fx_meta.h | build
	$(CC) $(CFLAGS) -c $< -o $@
build/port.elf: $(OBJS) linker.ld
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJS) -lgcc -o $@
$(ROM): build/port.elf tools/make_rom.py | dist
	$(OBJCOPY) -O binary $< $@.raw
	$(PYTHON) tools/make_rom.py $@.raw $@
	@rm -f $@.raw
	@ls -l $@
clean:
	rm -rf build dist
.PHONY: all clean
