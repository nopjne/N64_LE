# Build from Cygwin (not cmd/PowerShell). Set N64_INST to your n64 toolchain root.
all: little_endian_test.z64
.PHONY: all

BUILD_DIR = build
include $(N64_INST)/include/n64.mk

# PI ROM offset for be_cart.bin (must match be_cart.h BE_CART_ROM_OFFSET = 0x200000)
BE_CART_ROM_OFFSET = 2M

SRC = main.c
OBJS = $(BUILD_DIR)/main.o
DEPS = $(BUILD_DIR)/main.d

BE_CART_BIN = $(BUILD_DIR)/be_cart.bin
BE_CART_OFFSETS = $(BUILD_DIR)/be_cart_offsets.h

CFLAGS += -I$(BUILD_DIR)

little_endian_test.z64: N64_ROM_TITLE = "Little Endian Test"

$(BUILD_DIR)/little_endian_test.elf: $(OBJS)

$(BUILD_DIR)/be_ldl_ldr.o: be_ldl_ldr.S

$(BE_CART_OFFSETS): $(BUILD_DIR)/be_ldl_ldr.o
	@echo "    [GEN] be_cart_offsets.h"
	@off=$$($(N64_NM) $(BUILD_DIR)/be_ldl_ldr.o \
		| awk '/[Tt] be_ldl_lb_test$$/ {print $$1; exit}'); \
	{ echo '#ifndef BE_CART_OFFSETS_H'; \
	  echo '#define BE_CART_OFFSETS_H'; \
	  echo "#define BE_LDL_LB_TEST_OFF 0x$$off"; \
	  echo '#endif'; } > $@

$(BUILD_DIR)/main.o: $(BE_CART_OFFSETS)

$(BE_CART_BIN): $(BUILD_DIR)/be_ldl_ldr.o
	$(N64_OBJCOPY) -O binary -j .text.be_cart $< $@

# Main ELF (RDRAM) + be_cart.bin in cartridge ROM at BE_CART_ROM_OFFSET
little_endian_test.z64: $(BUILD_DIR)/little_endian_test.elf $(BE_CART_BIN)
	@echo "    [Z64] $@"
	$(N64_SYM) $(BUILD_DIR)/little_endian_test.elf $(BUILD_DIR)/little_endian_test.elf.sym
	cp $(BUILD_DIR)/little_endian_test.elf $(BUILD_DIR)/little_endian_test.elf.stripped
	$(N64_STRIP) -s $(BUILD_DIR)/little_endian_test.elf.stripped
	$(N64_ELFCOMPRESS) -o $(BUILD_DIR) -c $(N64_ROM_ELFCOMPRESS) $(BUILD_DIR)/little_endian_test.elf.stripped
	@rm -f $@
	$(N64_TOOL) $(N64_TOOLFLAGS) --toc --output $@ --align 256 \
		$(BUILD_DIR)/little_endian_test.elf.stripped --align 8 \
		$(BUILD_DIR)/little_endian_test.elf.sym --align 8 \
		-s $(BE_CART_ROM_OFFSET) -a 256 $(BE_CART_BIN)
	if [ ! -z "$(strip $(N64_ED64ROMCONFIGFLAGS))" ]; then \
		$(N64_ED64ROMCONFIG) $(N64_ED64ROMCONFIGFLAGS) $@; \
	fi

# n64tool --toc: -s 2M places be_cart.bin at file offset 0x201000 (not 0x200000)
BE_CART_ENTRY_VA = 0xB0201000

disasm: $(BUILD_DIR)/be_ldl_ldr.o $(BE_CART_BIN)
	@echo "    [DIS] be_cart -> $(BUILD_DIR)/be_cart_disasm.txt"
	@echo "# be_cart.bin in ROM (mips64-elf-objdump -j .text.be_cart)" > $(BUILD_DIR)/be_cart_disasm.txt
	@echo "# Uncached entry VA (VirtualUncachedAddr): $(BE_CART_ENTRY_VA)" >> $(BUILD_DIR)/be_cart_disasm.txt
	@echo "# LDL/LDR block @ section+0x80 (VA $(BE_CART_ENTRY_VA)+0x80)" >> $(BUILD_DIR)/be_cart_disasm.txt
	@echo "" >> $(BUILD_DIR)/be_cart_disasm.txt
	$(N64_OBJDUMP) -h -j .text.be_cart $(BUILD_DIR)/be_ldl_ldr.o >> $(BUILD_DIR)/be_cart_disasm.txt
	@echo "" >> $(BUILD_DIR)/be_cart_disasm.txt
	$(N64_OBJDUMP) -d -j .text.be_cart --disassemble-zeroes $(BUILD_DIR)/be_ldl_ldr.o >> $(BUILD_DIR)/be_cart_disasm.txt
	@echo "" >> $(BUILD_DIR)/be_cart_disasm.txt
	@echo "# Raw be_cart.bin (hex, same bytes as ROM)" >> $(BUILD_DIR)/be_cart_disasm.txt
	$(N64_OBJDUMP) -s $(BE_CART_BIN) >> $(BUILD_DIR)/be_cart_disasm.txt 2>/dev/null || xxd $(BE_CART_BIN) >> $(BUILD_DIR)/be_cart_disasm.txt
.PHONY: disasm

clean:
	rm -rf $(BUILD_DIR) *.z64 filesystem
.PHONY: clean

-include $(DEPS)
