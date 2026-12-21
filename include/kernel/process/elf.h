#pragma once

#include <utils/types.h>
#include <utils/object.h>

struct Elf64_Ehdr {
    unsigned char e_ident[16]; // ELF 标识
    U16 e_type;           // 文件类型
    U16 e_machine;        // 目标架构
    U32 e_version;        // ELF 版本
    U64 e_entry;          // 程序入口点虚拟地址
    U64 e_phoff;          // 程序头表偏移
    U64 e_shoff;          // 节头表偏移
    U32 e_flags;          // 处理器特定标志
    U16 e_ehsize;         // ELF 头部大小
    U16 e_phentsize;      // 程序头表项大小
    U16 e_phnum;          // 程序头表项数目
    U16 e_shentsize;      // 节头表项大小
    U16 e_shnum;          // 节头表项数目
    U16 e_shstrndx;       // 节名字符串表索引
};

struct Elf64_Phdr {
    U32 p_type;
    U32 p_flags;
    U64 p_offset;
    U64 p_vaddr;
    U64 p_paddr;
    U64 p_filesz;
    U64 p_memsz;
    U64 p_align;
};

namespace elf {
    Elf64_Ehdr parse_header(Object *obj);
    bool load(const Elf64_Ehdr &elf_header, Object *obj);
}

