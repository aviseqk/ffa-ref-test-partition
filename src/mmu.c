#include "sp_mmu.h"
#include "ffa/ffa_abi.h"

#include <stdint.h>

/* as 4KiB page */
#define MMU_PAGE_SHIFT		12U
#define MMU_PAGE_SIZE		(1ULL << MMU_PAGE_SHIFT)
#define MMU_TABLE_ENTRIES	512U
#define MMU_L2_BLOCK_SIZE	(1ULL << 21)		/* one L2 block represents 2MiB */
#define MMU_VA_LIMIT		(1ULL << 39)

#define MMU_OA_MASK_40BIT \
	(((1ULL << 40) - 1ULL) & ~(MMU_PAGE_SIZE - 1ULL))

#define MMU_BLOCK_MASK_40BIT \
	(((1ULL << 40) - 1ULL) & ~(MMU_L2_BLOCK_SIZE - 1ULL))

#define DESC_VALID		(1ULL << 0)
#define DESC_TABLE_OR_PAGE	(1ULL << 1)

#define DESC_BLOCK		DESC_VALID
#define DESC_TABLE		(DESC_VALID | DESC_TABLE_OR_PAGE)
#define DESC_PAGE		(DESC_VALID | DESC_TABLE_OR_PAGE)

// memory and permission attributes
#define DESC_ATTRIDX0		(0ULL << 2)
#define DESC_NS			(1ULL << 5)
#define DESC_AP_RO_EL1		(2ULL << 6)
#define DESC_AP_RW_EL1		(0ULL << 6)
#define DESC_SH_INNER		(3ULL << 8)
#define DESC_AF			(1ULL << 10)
#define DESC_PXN		(1ULL << 53)
#define DESC_UXN		(1ULL << 54)


#define SP_IMAGE_BASE		0x07000000ULL

// TCR fields
#define TCR_T0SZ_39BIT		25ULL
#define TCR_EPD1		(1ULL << 23)
#define TCR_IRGN0_WBWA		(1ULL << 8)
#define TCR_ORGN0_WBWA		(1ULL << 10)
#define TCR_SH0_INNER		(3ULL << 12)
#define TCR_TG0_4KB		(0ULL << 14)

/* Intermediate Physical Address Size, the IPA that Stage-1 produces, we observed shared page address by
 * hafnium was below the 40-bit limit, providing Stage-1 Output Address size available to next translation stage i.e. Stage-2 */
#define TCR_IPS_40BIT		(2ULL << 32)	

#define SCTLR_EL1_M		(1ULL << 0)

/* actual page-tables in storage */
// TODO: replace it with multi-entry capable page entries table like generic mmu_{l1/l2/l3}_table and do hierarchically
// mapping and unmapping rather than case specific table storages like l1_secure_table, l3_mailbox_table, etc, towards a more reusable and smarter MMU mapping system
static uint64_t l1_table[MMU_TABLE_ENTRIES] __attribute__((aligned(MMU_PAGE_SIZE)));

static uint64_t l2_secure_table[MMU_TABLE_ENTRIES] __attribute__((aligned(MMU_PAGE_SIZE)));

static uint64_t l3_mailbox_table[MMU_TABLE_ENTRIES] __attribute__((aligned(MMU_PAGE_SIZE)));

static uint64_t l2_ns_table[MMU_TABLE_ENTRIES] __attribute__((aligned(MMU_PAGE_SIZE)));

static uint64_t l3_ns_table[MMU_TABLE_ENTRIES] __attribute__((aligned(MMU_PAGE_SIZE)));

static int ns_mapping_installed;


static void zero_table(uint64_t *table)
{
	for (unsigned int i = 0; i < MMU_TABLE_ENTRIES; ++i)
		table[i] = 0;
}

static void zero_all_tables(void)
{
	zero_table(l1_table);
	zero_table(l2_secure_table);
	zero_table(l3_mailbox_table);
	zero_table(l2_ns_table);
	zero_table(l3_ns_table);
}

/* constructs an L1 or L2 table descriptor 
 *
 * NSTable[63] = 0 -> this makes sure we do not select whether constrituets memory page is secure or not, 
 * as in secure virtualization, root table contain mappingsfor both secure and non-secure OA, and bit63 selection
 * can force it to be Non-Secure */
static uint64_t table_descriptor(const uint64_t *table)
{
	return ((uint64_t)(uintptr_t)table & MMU_OA_MASK_40BIT) | DESC_TABLE;
}

// TODO: add generic block_descriptor api too, where perms or attributes can be passed as arguments/parameters like `page_descriptor` fx.
// TODO: thus assigning different permissions to different sections within code like .text, .data, .bss, etc
static uint64_t secure_image_block_descriptor(uint64_t address)
{
	/* selecting 
	 * EL1: RW, executable
	 * EL0: execute-never 
	 * Normal WB, Inner Shareable 
	 * No NS bit, hence secure IPA space and no PXN, meaning priveleged execution is allowed
	 * for our image's code */

	return (address & MMU_BLOCK_MASK_40BIT) |
		DESC_BLOCK | DESC_ATTRIDX0 | DESC_SH_INNER |
		DESC_AF | DESC_UXN;
}

static uint64_t page_descriptor(uint64_t address, int nonsecure, int read_only)
{
	uint64_t desc = (address & MMU_OA_MASK_40BIT) |
		DESC_PAGE | DESC_ATTRIDX0 | DESC_SH_INNER |
		DESC_AF | DESC_PXN | DESC_UXN;

	if (nonsecure)
		desc |= DESC_NS;
	if (read_only)
		desc |= DESC_AP_RO_EL1;
	return desc;
}


/* Stage-1 configuration for our SP MMU mapping
 * 
 * TTBR0:	39bit VA space, 4KiB Granule 
 *
 * also, we keep the mappoing of SP Image and Mailboxes as Secure IPA */
int sp_mmu_init(void)
{
	uint64_t mair = 0xFFULL;
	uint64_t tcr;
	uint64_t ttbr0;
	uint64_t sctlr;

	tcr = TCR_T0SZ_39BIT | TCR_EPD1 | TCR_IRGN0_WBWA | TCR_ORGN0_WBWA |
		TCR_SH0_INNER | TCR_TG0_4KB | TCR_IPS_40BIT;

	// confirming SP_IMAGE_BASE is 2MiB block-aligned as our current approach maps it as a direct 2MiB block descriptor
	if ((SP_IMAGE_BASE & (MMU_L2_BLOCK_SIZE - 1ULL)) != 0)
		return -1;

	// confirm if the mailboxes buffers are also 4KiB aligned or not. 
	// also checking whether both mailbox buffers i.e. Rx and Tx must be within 2MiB region as we have one L3 table for mailboxes
	if ((SP_TX_BUFFER_ADDR & (MMU_PAGE_SIZE - 1ULL)) != 0 ||
	    (SP_RX_BUFFER_ADDR & (MMU_PAGE_SIZE - 1ULL)) != 0 ||
	    (SP_RX_BUFFER_ADDR >> 21) != (SP_TX_BUFFER_ADDR >> 21))
		return -2;
	
	zero_all_tables();
	ns_mapping_installed = 0;

	l1_table[0] = table_descriptor(l2_secure_table);

	// mapping the secure image as one 2MiB block
	uint64_t l2_secure_table_image_index = (SP_IMAGE_BASE >> 21) & 0x1FFU;
	l2_secure_table[l2_secure_table_image_index] = secure_image_block_descriptor(SP_IMAGE_BASE);

	// mailboxes are secure IPA mappings, so l2_secure_table_mappings for l3 tables of mailboxes
	uint64_t l2_secure_table_mailbox_index = (SP_RX_BUFFER_ADDR >> 21) & 0x1FFU;
	l2_secure_table[l2_secure_table_mailbox_index] = table_descriptor(l3_mailbox_table);

	// mapping the Rx and Tx buffer as pages
	uint64_t l3_rx_buffer_page_index = (SP_RX_BUFFER_ADDR >> 12) & 0x1FFU;
	l3_mailbox_table[l3_rx_buffer_page_index] = page_descriptor(SP_RX_BUFFER_ADDR, 0, 1);

	uint64_t l3_tx_buffer_page_index = (SP_TX_BUFFER_ADDR >> 12) & 0x1FFU;
	l3_mailbox_table[l3_tx_buffer_page_index] = page_descriptor(SP_TX_BUFFER_ADDR, 0, 0);

	ttbr0 = (uint64_t)(uintptr_t)l1_table;

	asm volatile("msr mair_el1, %0" :: "r"(mair) : "memory");

	asm volatile("msr tcr_el1, %0" :: "r"(tcr) : "memory");

	asm volatile("msr ttbr0_el1, %0" :: "r"(ttbr0) : "memory");

	asm volatile(
		"dsb sy\n"
		"tlbi vmalle1is\n"
		"dsb ish\n"
		"isb\n"
		::: "memory");

	// enable the MMU i.e. Stage-1 translation
	asm volatile("mrs %0, sctlr_el1" : "=r"(sctlr));

	sctlr |= SCTLR_EL1_M;

	asm volatile("msr sctlr_el1, %0\n\tisb" :: "r"(sctlr) : "memory");

	return 0;
}

/* do a non-secure IPA mapping for retrieved memory */
int sp_mmu_map_ns_pages(uint64_t ipa, uint32_t page_count)
{
	uint64_t end;
	uint64_t l1_index, l2_index, l3_index;
	uint64_t last_l3_index;
	uint64_t sctlr;

	asm volatile("mrs %0, sctlr_el1" : "=r"(sctlr));
	if ((sctlr & SCTLR_EL1_M) == 0)
		return -6;

	if ((ipa & (MMU_PAGE_SIZE - 1ULL)) != 0 || page_count == 0)
		return -1;

	end = ipa + (uint64_t)page_count * MMU_PAGE_SIZE;

	if (end > MMU_VA_LIMIT || ipa >= MMU_VA_LIMIT)
		return -2;

	// ensuring that the need fits within one L3 table that is for the non-secure mappings
	if (((ipa & (MMU_L2_BLOCK_SIZE - 1ULL)) + 
			(uint64_t)page_count * MMU_PAGE_SIZE) > MMU_L2_BLOCK_SIZE)
		return -5;

	if (ns_mapping_installed)
		return -3;

	l1_index = (ipa >> 30) & 0x1FFU;
	l2_index = (ipa >> 21) & 0x1FFU;
	l3_index = (ipa >> 12) & 0x1FFU;

	last_l3_index = l3_index + page_count - 1ULL;

	if (l1_index == 0)
		return -4;	// error because l1[0] is being used for secure SP image and mailbox mappings
	
	if (last_l3_index >= MMU_TABLE_ENTRIES)
		return -5;

	// if already occupied, do not replace the mapping
	if (l1_table[l1_index] != 0)
		return -7;

	zero_table(l2_ns_table);
	zero_table(l3_ns_table);

	// do the mapping
	l1_table[l1_index] = table_descriptor(l2_ns_table);
	l2_ns_table[l2_index] = table_descriptor(l3_ns_table);
	
	// populate the l3 entries
	for (uint32_t i = 0; i < page_count; ++i) {
		uint64_t page_ipa = ipa + (uint64_t)i * MMU_PAGE_SIZE;

		l3_ns_table[l3_index + i] = page_descriptor(page_ipa, 1, 1);
	}

	// invalidate old stage-1 translations
	asm volatile(
		"dsb sy\n"
		"tlbi vmalle1is\n"
		"dsb ish\n"
		"isb\n"
		::: "memory");

	ns_mapping_installed = 1;

	return 0;
}

/* unmap removes the stage-1 entries for ns page */
int sp_mmu_unmap_ns_pages(uint64_t va, uint32_t page_count)
{
	uint64_t l1_index, l2_index, l3_index;
	uint64_t last_l3_index;
	uint64_t end;

	if ((va & (MMU_PAGE_SIZE - 1ULL)) != 0 || page_count == 0)
		return -1;

	end = va + (uint64_t)page_count * MMU_PAGE_SIZE;

	if (end > MMU_VA_LIMIT || va >= MMU_VA_LIMIT)
		return -2;

	l1_index = (va >> 30) & 0x1FFU;
	l2_index = (va >> 21) & 0x1FFU;
	l3_index = (va >> 12) & 0x1FFU;

	last_l3_index = l3_index + page_count - 1ULL;

	// error because l1[0] is being used for secure SP image and mailbox mappings
	if (l1_index == 0)
		return -3;

	if (last_l3_index >= MMU_TABLE_ENTRIES)
		return -5;

	if (l1_table[l1_index] != table_descriptor(l2_ns_table) ||
		l2_ns_table[l2_index] != table_descriptor(l3_ns_table)) {
		ffa_console_puts("[SP] [MMU]: requested VA does not have valid L1 or L2 mappings for it to be unmapped\r\n");
		return -6;
	}

	for (uint32_t i = 0; i < page_count; ++i) {
		if (l3_ns_table[l3_index + i] == 0) {
			ffa_console_puts("[SP] [MMU]: requested page is already unmapped from SP's MMU Stage-1\r\n");
			return -7;
		}
	}
	ffa_console_puts("[SP] [MMU] Unmapping the Non-Secure IPA range: ");
	print_hex64(va);

	// zero/invalidate the l3 entries
	for (uint32_t i = 0; i < page_count; ++i) {
		l3_ns_table[l3_index + i] = 0;
	}

	// invalidate old stage-1 translations
	asm volatile(
		"dsb ishst\n"
		"tlbi vmalle1is\n"
		"dsb ish\n"
		"isb\n"
		::: "memory");

	return 0;
}
