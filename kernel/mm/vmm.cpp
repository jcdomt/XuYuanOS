#include <stdint.h>

#include <arch/vmm.h>

#include <kernel/mm/vmm.h>
#include <kernel/mm/pmm.h>

uint64_t mm::vmm::g_kroot = 0;

void mm::vmm::set_global_kroot(uint64_t kroot) {
    g_kroot = kroot;
}

uint64_t mm::vmm::create_page_table() {
    return arch::create_page_table();
}

void mm::vmm::map_page(uint64_t root, uint64_t virt_addr, uint64_t phys_addr, uint32_t flags) {
    uint64_t arm64_attrs = arch::translate_flags(flags);
    arch::map_page(root, virt_addr, phys_addr, arm64_attrs);
}

uint64_t mm::vmm::virt_to_phys(uint64_t root, uint64_t virt_addr) {
    return arch::virt_to_phys(root, virt_addr);
}

void mm::vmm::free_page_table(uint64_t root) {
    arch::free_page_table(root);
}