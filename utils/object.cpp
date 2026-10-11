#include <utils/object.h>

#include <kernel/mm/mm.h>
#include <kernel/mm/vmm.h>
#include <kernel/mm/pmm.h>

#include <utils/string.h>
using namespace mm;

bool Object::read_from_kernel_image(U64 start, U64 end) {
    U64 image_size = end - start;
    if (end <= start) {
        return 0;
    }

    set_image(start, end);

    if (phys_pages_head != nullptr) {
        this->cleanup(); // 如果已经有物理页，先清理
    }

    phys_page *last = nullptr;
    for (U64 offset = 0; offset < image_size; offset += PAGE_SIZE) {
        U64 phys_page = pmm::alloc_page();
        if (!phys_page) {
            // @TODO: 分配失败，清理已分配的页表和物理页
            this->cleanup();
            return false;
        }

        U64 chunk_size = (image_size - offset) < PAGE_SIZE ? (image_size - offset) : PAGE_SIZE;
        void *kva = (void *)(phys_page + KERNEL_OFFSET_BASE);
        memset(kva, 0, PAGE_SIZE);
        memcpy(kva, (void *)(start + offset), chunk_size);
        // 将新分配的物理页添加到链表中
        struct phys_page *new_page = new struct phys_page;
        new_page->phys_addr = phys_page;
        new_page->next = nullptr;
        new_page->vaddr = base_vaddr + offset;
        if (phys_pages_head == nullptr) {
            last = phys_pages_head = new_page;
        } else {
            last->next = new_page;
            last = new_page;
        }
    }

    return true;
}

bool Object::init_page_table() {
    if (page_root != 0) {
        return true;
    }
    page_root = vmm::create_page_table();
    return page_root != 0;
}

bool Object::map_physical_page(U64 vaddr, U64 phys_addr, U64 flags) {
    if (vaddr % PAGE_SIZE != 0 || phys_addr % PAGE_SIZE != 0) {
        return false;
    }
    if (!init_page_table()) {
        return false;
    }

    vmm::map_page(page_root, vaddr, phys_addr, flags);

    struct phys_page *new_page = new struct phys_page;
    if (!new_page) {
        return false;
    }
    new_page->vaddr = vaddr;
    new_page->phys_addr = phys_addr;
    new_page->next = phys_pages_head;
    phys_pages_head = new_page;
    return true;
}

bool Object::cleanup() {
    // 清理物理页链表
    struct phys_page *current = phys_pages_head;
    while (current) {
        struct phys_page *next = current->next;
        pmm::free_page(current->phys_addr);
        delete current;
        current = next;
    }
    phys_pages_head = nullptr;

    // 清理页表
    if (page_root != 0) {
        vmm::free_page_table(page_root);
        page_root = 0;
    }

    return true;
}

bool Object::map_page(U64 flags) {
    if (!init_page_table())
        return false;

    if (base_vaddr % PAGE_SIZE != 0)
        return false;

    for (phys_page* i = phys_pages_head;
         i != nullptr;
         i = i->next) {
        vmm::map_page(page_root, i->vaddr, i->phys_addr, flags);

    }

    return true;
}