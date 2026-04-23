# SimpleOS libc — cross-compiled for x86_64-elf, freestanding.
# Produces:
#   libc.a        static library linked by userland programs
#   hello.bin     flat binary of examples/hello linked at 0x400000,
#                 suitable for .incbin into the kernel ELF

ROOT      ?= $(abspath ..)
BUILD     ?= $(ROOT)/build
BUILD_DIR := $(BUILD)/libc
SRC       := $(CURDIR)/src
INC       := $(CURDIR)/include
EXAMPLES  := $(CURDIR)/examples

CROSS   ?= $(ROOT)/toolchain/out/bin/x86_64-elf-
CC      := $(CROSS)gcc
AR      := $(CROSS)ar
LD      := $(CROSS)ld
OBJCOPY := $(CROSS)objcopy

CFLAGS  := -std=gnu11 \
           -ffreestanding -fno-stack-protector -fno-stack-check \
           -fno-PIC -fno-PIE -fno-asynchronous-unwind-tables \
           -fno-omit-frame-pointer \
           -mcmodel=small -mno-red-zone \
           -mgeneral-regs-only \
           -m64 \
           -Wall -Wextra -O2 -g \
           -nostdinc \
           -I$(INC)

CSRCS   := $(shell find $(SRC) -name '*.c')
SSRCS   := $(shell find $(SRC) -name '*.S')
OBJS    := $(patsubst $(SRC)/%.c,$(BUILD_DIR)/%.o,$(CSRCS)) \
           $(patsubst $(SRC)/%.S,$(BUILD_DIR)/%.o,$(SSRCS))

LIBC_A  := $(BUILD_DIR)/libc.a
CRT0_O  := $(BUILD_DIR)/crt0.o

HELLO_O   := $(BUILD_DIR)/examples/hello.o
HELLO_ELF := $(BUILD_DIR)/examples/hello.elf
HELLO_BIN := $(BUILD_DIR)/hello.bin

INIT_O    := $(BUILD_DIR)/examples/init.o
INIT_ELF  := $(BUILD_DIR)/examples/init.elf
INIT_BIN  := $(BUILD_DIR)/init.bin

LDSCRIPT := $(CURDIR)/userland.ld

.PHONY: all clean libc examples
all: libc examples

libc: $(LIBC_A)

$(BUILD_DIR)/%.o: $(SRC)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: $(SRC)/%.S
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# The archive contains every non-crt0 object; crt0 is linked in separately
# by each program so it lands at the start of .text.
AR_OBJS := $(filter-out $(CRT0_O),$(OBJS))

$(LIBC_A): $(AR_OBJS)
	@mkdir -p $(dir $@)
	$(AR) rcs $@ $^

examples: $(HELLO_BIN) $(INIT_BIN)

$(HELLO_O): $(EXAMPLES)/hello.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(HELLO_ELF): $(HELLO_O) $(CRT0_O) $(LIBC_A) $(LDSCRIPT)
	@mkdir -p $(dir $@)
	$(LD) -nostdlib -static -T $(LDSCRIPT) -o $@ \
	      $(CRT0_O) $(HELLO_O) $(LIBC_A)

$(HELLO_BIN): $(HELLO_ELF)
	$(OBJCOPY) -O binary $< $@

$(INIT_O): $(EXAMPLES)/init.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(INIT_ELF): $(INIT_O) $(CRT0_O) $(LIBC_A) $(LDSCRIPT)
	@mkdir -p $(dir $@)
	$(LD) -nostdlib -static -T $(LDSCRIPT) -o $@ \
	      $(CRT0_O) $(INIT_O) $(LIBC_A)

$(INIT_BIN): $(INIT_ELF)
	$(OBJCOPY) -O binary $< $@

clean:
	rm -rf $(BUILD_DIR)
