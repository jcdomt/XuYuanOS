ARCH ?= arm64
BOARD ?= qemu_virt

include arch/$(ARCH)/toolchain.mk

CROSS_COMPILE ?= aarch64-linux-gnu-

CC      := $(CROSS_COMPILE)gcc
CXX     := $(CROSS_COMPILE)g++
LD      := $(CROSS_COMPILE)ld
OBJCOPY := $(CROSS_COMPILE)objcopy
NM      := $(CROSS_COMPILE)nm

TOP := $(CURDIR)

ifeq ($(BOARD),rk3566)
	BOARD_FLAGS := -DXUYUAN_BOARD_RK3566
else ifneq ($(BOARD),qemu_virt)
	$(error Unsupported BOARD '$(BOARD)'; use qemu_virt or rk3566)
endif

# Debug
DEBUG      ?= 0
QEMU_DEBUG ?= 0

ifeq ($(DEBUG),1)
	DEBUG_FLAGS := -g -O0
else
	DEBUG_FLAGS := -O2
endif

ifeq ($(QEMU_DEBUG),1)
	QEMU_FLAGS := -s -S
else
	QEMU_FLAGS :=
endif

# Compiler flags
CFLAGS := \
	-ffreestanding \
	-fno-builtin \
	-fno-stack-protector \
	-fno-pie \
	-fno-asynchronous-unwind-tables \
	-fno-exceptions \
	-fno-rtti \
	-fno-threadsafe-statics \
	-mgeneral-regs-only \
	$(BOARD_FLAGS) \
	$(DEBUG_FLAGS) \
	-Wall \
	-Wextra \
	-I$(TOP)/include \
	-I$(TOP)/arch/$(ARCH)/include

ASFLAGS := \
	-ffreestanding \
	$(DEBUG_FLAGS)

LDFLAGS := \
	-T linker.ld \
	-nostdlib

export TOP
export ARCH
export CC CXX LD OBJCOPY
export CFLAGS ASFLAGS

# 当前目录中的源文件
CPP_SRCS := $(wildcard *.cpp)
ASM_SRCS := $(wildcard *.S)

OBJS := \
	$(CPP_SRCS:.cpp=.o) \
	$(ASM_SRCS:.S=.o)

# 自动发现所有包含 Makefile 的子目录
SUBDIRS := $(dir $(wildcard */Makefile))

.PHONY: all clean run $(SUBDIRS)

all: kernel.elf kernel.bin kernel.img

# 编译链接脚本
LAYOUT_HEADER := arch/$(ARCH)/include/board/common.h
LINKER_SCRIPT := linker.gen.ld
LDFLAGS := -T $(LINKER_SCRIPT) -nostdlib

# 把这条规则放在 all 之后
$(LINKER_SCRIPT): linker.ld $(LAYOUT_HEADER)
	$(CC) -E -P -x assembler-with-cpp $(BOARD_FLAGS) \
		-Iarch/$(ARCH)/include $< -o $@


# 当前目录源码编译

%.o: %.cpp
	$(CXX) $(CFLAGS) -MMD -MP -c $< -o $@

%.o: %.S
	$(CC) $(ASFLAGS) -c $< -o $@

# 递归构建所有子目录
$(SUBDIRS):
	$(MAKE) -C $@

# Kernel

kernel.elf: $(LINKER_SCRIPT) $(OBJS) $(SUBDIRS)
	$(LD) $(LDFLAGS) \
		$(OBJS) \
		$(shell find . -mindepth 2 -name '*.o') \
		-o $@

kernel.bin: kernel.elf
	$(OBJCOPY) -O binary $< $@

# U-Boot image
MKIMAGE ?= mkimage

kernel.img: kernel.bin kernel.elf
	@set -e; \
	symbols="$$($(NM) -n kernel.elf)"; \
	load="$$(printf '%s\n' "$$symbols" | awk '$$3 == "__boot_start" { print "0x" $$1 }')"; \
	entry="$$(printf '%s\n' "$$symbols" | awk '$$3 == "_start" { print "0x" $$1 }')"; \
	test -n "$$load"; \
	test -n "$$entry"; \
	$(MKIMAGE) \
		-A arm64 \
		-O linux \
		-T kernel \
		-C none \
		-a "$$load" \
		-e "$$entry" \
		-n "XuYuanOS" \
		-d $< $@

# Clean
clean:
	rm -f $(OBJS) $(OBJS:.o=.d) *.elf *.bin *.img
	@for dir in $(SUBDIRS); do \
		$(MAKE) -C $$dir clean; \
	done

# Run
QEMU ?= qemu-system-aarch64

QEMU_MACHINE := -M virt,gic-version=2,secure=off
QEMU_CPU := -cpu cortex-a53
QEMU_MEMORY := -m 512M
QEMU_CONSOLE := -nographic

run: kernel.elf
	$(QEMU) \
		$(QEMU_MACHINE) \
		$(QEMU_CPU) \
		$(QEMU_MEMORY) \
		$(QEMU_CONSOLE) \
		$(QEMU_FLAGS) \
		-kernel kernel.elf

# Dependencies
-include $(OBJS:.o=.d)
