BUILD = build

BOOT       = $(BUILD)/boot.bin
KERNEL_ELF = $(BUILD)/kernel.elf
KERNEL_BIN = $(BUILD)/kernel.bin
IMAGE      = $(BUILD)/oas.img

# Додали convert.cpp до списку вихідних файлів ядра
KERNEL_SRCS = kernel/kernel.cpp \
              drivers/vga.cpp \
              lib/kstring.cpp \
              lib/convert.cpp \
			  lib/raw.cpp\
			  lib/print.cpp\
			  lib/fs.cpp\
			  lib/acpi.cpp


KERNEL_OBJS = $(patsubst %.cpp,$(BUILD)/%.o,$(KERNEL_SRCS))

CXX     = g++
AS      = nasm
LD      = ld
OBJCOPY = objcopy
QEMU    = qemu-system-x86_64

# Прапорці для 64-бітного ядра
CXXFLAGS = -m64 -ffreestanding -fno-pie \
           -mno-red-zone -mno-sse -mno-mmx \
           -fno-stack-protector -fno-exceptions \
           -fno-rtti -fno-asynchronous-unwind-tables \
           -nostdinc -Iinclude -Wall -Wextra

.PHONY: all run clean

all: run

# Створюємо всі необхідні підпапки автоматично (включно з lib)
$(BUILD) $(BUILD)/kernel $(BUILD)/drivers $(BUILD)/lib:
	mkdir -p $@

$(BOOT): boot/boot.asm | $(BUILD)
	$(AS) -f bin $< -o $@

# Універсальне правило для компіляції будь-якого .cpp у .o (працює і для convert.cpp)
$(BUILD)/%.o: %.cpp | $(BUILD)/kernel $(BUILD)/drivers $(BUILD)/lib
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Лінкуємо всі об'єктні файли (тепер сюди автоматично потрапить і convert.o)
$(KERNEL_ELF): $(KERNEL_OBJS) linker.ld
	$(LD) -m elf_x86_64 -z max-page-size=0x1000 -T linker.ld -o $@ $(KERNEL_OBJS)

$(KERNEL_BIN): $(KERNEL_ELF)
	$(OBJCOPY) -O binary $< $@

$(IMAGE): $(BOOT) $(KERNEL_BIN)
	cat $(BOOT) $(KERNEL_BIN) > $@
	truncate -s 4194304 $@

run: $(IMAGE)
	$(QEMU) -drive format=raw,file=$(IMAGE)

clean:
	rm -rf $(BUILD)
