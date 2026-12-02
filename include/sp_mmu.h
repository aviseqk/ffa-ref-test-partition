#ifndef SP_MMU_H
#define SP_MMU_H

#include <stdint.h>

int sp_mmu_init(void);

int sp_mmu_map_ns_pages(uint64_t ipa, uint32_t page_count);

#endif
