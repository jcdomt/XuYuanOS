#pragma once

#include <utils/types.h>


// 内核内存对象
class Object {
    private:
        U64 base_vaddr;
        U64 page_root;
        struct phys_page {
            U8 index;
            U64 phys_addr;
            phys_page *next;
        } *phys_pages_head;

    public:
        Object(U64 base_vaddr):
            base_vaddr(base_vaddr),
            page_root(0),
            phys_pages_head(nullptr) {}

        bool set_base_offset(U64 offset) {
            base_vaddr = offset;
            return true;
        }
        U64 get_base_offset() const {
            return base_vaddr;
        }
        bool read_from_kernel_image(U64 start, U64 end);
        bool map_page(U64 flags);
        U64 get_page_root() {return page_root;}

        bool cleanup();
};