#pragma once

#include <utils/types.h>


// 内核内存对象
class Object {
    private:
        U64 base_vaddr;
        U64 page_root;
        U64 image_start;
        U64 image_end;
        struct phys_page {
            U64 vaddr;
            U64 phys_addr;
            phys_page *next;
        } *phys_pages_head;

    public:
        Object(U64 base_vaddr):
            base_vaddr(base_vaddr),
            page_root(0),
            image_start(0),
            image_end(0),
            phys_pages_head(nullptr) {}

        bool set_base_offset(U64 offset) {
            base_vaddr = offset;
            return true;
        }
        U64 get_base_offset() const {
            return base_vaddr;
        }
        void set_image(U64 start, U64 end) {
            image_start = start;
            image_end = end;
        }
        U64 get_image_start() const { return image_start; }
        U64 get_image_end() const { return image_end; }
        bool init_page_table();
        bool map_physical_page(U64 vaddr, U64 phys_addr, U64 flags);
        bool read_from_kernel_image(U64 start, U64 end);
        bool map_page(U64 flags);
        U64 get_page_root() {return page_root;}

    

        bool cleanup();
};