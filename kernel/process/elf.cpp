#include <kernel/process/elf.h>
#include <kernel/mm/mm.h>
#include <kernel/mm/pmm.h>
#include <kernel/mm/vmm.h>
#include <utils/string.h>

static constexpr U32 PT_LOAD = 1;
static constexpr U32 PF_X = 1;
static constexpr U32 PF_W = 2;
static constexpr U32 PF_R = 4;

static U64 align_down(U64 value) {
    return value & ~(mm::PAGE_SIZE - 1);
}

static U64 align_up(U64 value) {
    return (value + mm::PAGE_SIZE - 1) & ~(mm::PAGE_SIZE - 1);
}

static bool range_valid(U64 offset, U64 size, U64 total) {
    return offset <= total && size <= total - offset;
}

// ELF 格式解析
Elf64_Ehdr elf::parse_header(Object *obj) {
    Elf64_Ehdr *elf_header =
        reinterpret_cast<Elf64_Ehdr *>(obj->get_image_start());
    if (memcmp(elf_header->e_ident, "\x7F""ELF", 4) != 0) {
        // 不是有效的 ELF 文件
        return Elf64_Ehdr{};
    }
    return *elf_header;
}

// ELF 加载器
bool elf::load(const Elf64_Ehdr &elf_header, Object *obj) {
    if (obj == nullptr || obj->get_image_start() == 0 ||
        elf_header.e_phentsize != sizeof(Elf64_Phdr)) {
        return false;
    }

    U64 image_size = obj->get_image_end() - obj->get_image_start();
    U64 phdr_size = static_cast<U64>(elf_header.e_phnum) * elf_header.e_phentsize;
    if (!range_valid(elf_header.e_phoff, phdr_size, image_size) ||
        !obj->init_page_table()) {
        return false;
    }

    Elf64_Phdr *program_headers = reinterpret_cast<Elf64_Phdr *>(
        obj->get_image_start() + elf_header.e_phoff);
    for (U16 i = 0; i < elf_header.e_phnum; ++i) {
        const Elf64_Phdr &ph = program_headers[i];
        if (ph.p_type != PT_LOAD) {
            continue;
        }
        if (ph.p_filesz > ph.p_memsz ||
            !range_valid(ph.p_offset, ph.p_filesz, image_size) ||
            ph.p_vaddr + ph.p_memsz < ph.p_vaddr) {
            return false;
        }

        U64 segment_start = align_down(ph.p_vaddr);
        U64 segment_end = align_up(ph.p_vaddr + ph.p_memsz);
        U64 flags = VM_USER;
        if (ph.p_flags & PF_R) flags |= VM_READ;
        if (ph.p_flags & PF_W) flags |= VM_WRITE;
        if (ph.p_flags & PF_X) flags |= VM_EXEC;

        for (U64 addr = segment_start; addr < segment_end; addr += mm::PAGE_SIZE) {
            if (mm::vmm::virt_to_phys(obj->get_page_root(), addr) == 0) {
                U64 phys_page = mm::pmm::alloc_page();
                if (!phys_page) {
                    return false;
                }
                void *page = reinterpret_cast<void *>(phys_page + mm::KERNEL_OFFSET_BASE);
                memset(page, 0, mm::PAGE_SIZE);
                if (!obj->map_physical_page(addr, phys_page, flags)) {
                    mm::pmm::free_page(phys_page);
                    return false;
                }
            }
        }

        for (U64 copied = 0; copied < ph.p_memsz;) {
            U64 vaddr = ph.p_vaddr + copied;
            U64 page_vaddr = align_down(vaddr);
            U64 page_offset = vaddr - page_vaddr;
            U64 chunk = mm::PAGE_SIZE - page_offset;
            if (chunk > ph.p_memsz - copied) chunk = ph.p_memsz - copied;
            U64 phys_page = mm::vmm::virt_to_phys(obj->get_page_root(), page_vaddr);
            memset(reinterpret_cast<void *>(phys_page + mm::KERNEL_OFFSET_BASE + page_offset),
                   0, chunk);
            copied += chunk;
        }

        for (U64 copied = 0; copied < ph.p_filesz;) {
            U64 vaddr = ph.p_vaddr + copied;
            U64 page_vaddr = align_down(vaddr);
            U64 page_offset = vaddr - page_vaddr;
            U64 chunk = mm::PAGE_SIZE - page_offset;
            if (chunk > ph.p_filesz - copied) chunk = ph.p_filesz - copied;
            U64 phys_page = mm::vmm::virt_to_phys(obj->get_page_root(), page_vaddr);
            void *dest = reinterpret_cast<void *>(
                phys_page + mm::KERNEL_OFFSET_BASE + page_offset);
            void *src = reinterpret_cast<void *>(
                obj->get_image_start() + ph.p_offset + copied);
            memcpy(dest, src, chunk);
            copied += chunk;
        }
    }
    return true;
}