#include "ffa/ffa_abi.h"
#include "sp_mmu.h"
#include <stdint.h>

#define FFA_MEM_NORMAL				(1 << 5)
#define FFA_MEM_DEVICE				(1 << 4)

#define FFA_MEM_NON_CACHEABLE			(1 << 2)
#define FFA_MEM_WRITE_BACK			(3 << 2)

#define FFA_DEVICE_nGnRnE			(0 << 2)
#define FFA_DEVICE_nGnRE			(1 << 2)
#define FFA_DEVICE_nGRE				(2 << 2)
#define FFA_DEVICE_GRE				(3 << 2)

#define FFA_MEM_NON_SHAREABLE			(0)
#define FFA_MEM_OUTER_SHAREABLE			(2)
#define FFA_MEM_INNER_SHAREABLE			(3)

/* flags usage for FFA_MEM_{DONATE/SHARE/LEND} ABIs */
/* if memory region contents must be zeroed by relayer after it has 
 * been unmapped from the sender/owner regime */
#define FFA_MEM_FLAG_ZERO_MEM			(1 << 0)
/* if hypervisor can time slice this memory operatrion */
#define FFA_MEM_FLAG_TIME_SLICE			(1 << 1)

/* flags usage for FFA_MEM_RETRIEVE_{REQ/RESP} ABIs */
#define FFA_MEM_FLAG_RETRIEVE_TYPE_IN_RESP	(0 << 3)
#define FFA_MEM_FLAG_RETRIEVE_TYPE_SHARE	(1 << 3)
#define FFA_MEM_FLAG_RETRIEVE_TYPE_LEND		(2 << 3)
#define FFA_MEM_FLAG_RETRIEVE_TYPE_DONATE	(3 << 3)

struct ffa_mem_transaction {
	uint16_t sender_id;
	uint16_t attributes;
	uint32_t flags;
	uint64_t handle;
	uint64_t tag;
	uint32_t ep_mem_access_size;
	uint32_t ep_mem_access_count;
	uint32_t ep_mem_access_offset;
	uint32_t reserved[3];
};

struct ffa_mem_region_addr_range {
	uint64_t address;
	uint32_t pg_count;
	uint32_t reserved;
};

struct ffa_composite_mem_region {
	uint32_t total_pg_count;
	uint32_t addr_range_count;
	uint64_t reserved;

	struct ffa_mem_region_addr_range constituents[];
};


#define FFA_MEM_PERM_EXEC			(1ULL << 3)
#define FFA_MEM_PERM_NOEXEC			(1ULL << 2)
#define FFA_MEM_PERM_RW				(1ULL << 1)
#define FFA_MEM_PERM_RO				(1ULL << 0)
struct ffa_mem_region_access_permissions {
	uint16_t endpoint_id;
	uint8_t perms;
	uint8_t flags;
};

struct ffa_mem_region_access_attrs {
	struct ffa_mem_region_access_permissions perms;
	uint32_t composite_offset;
	uint8_t cookie[16];
	uint64_t reserved;
};

static int parse_retrieve_response(void *rx_buffer, uint32_t fragment_length,
		uint16_t exp_endpoint_id, struct ffa_retrieve_result *result)
{
	const uint8_t *base = (const uint8_t *)rx_buffer;

	const struct ffa_mem_transaction *tran_desc;
	const struct ffa_mem_region_access_attrs *regions;
	const struct ffa_mem_region_access_attrs *access = NULL;
	const struct ffa_composite_mem_region *comp_region;
	const struct ffa_mem_region_addr_range *constituents;

	uint32_t access_size, access_count, access_offset, composite_offset;

	uint64_t page_count_sum = 0;

	if (!rx_buffer || !result)
		return FFA_LOCAL_ERR_BAD_RETURN;

	if (fragment_length < sizeof(*tran_desc)) {
		ffa_console_puts("[SP] Retrieve Response too small for ffa_mem_transaction_header\r\n");
		return FFA_LOCAL_ERR_BAD_RETURN;
	}

	asm volatile("dmb ish" ::: "memory");

	tran_desc = (struct ffa_mem_transaction *)base;
	ffa_console_puts("[SP] Retrieved Memory Transaction Descriptor Diagnostics\r\n");


	ffa_console_puts("	Transaction descriptor\r\n\n");
	ffa_console_puts("	Sender Id	= ");
	print_hex16(tran_desc->sender_id);
	ffa_console_puts("	Attributes	= ");
	print_hex16(tran_desc->attributes);
	ffa_console_puts("	Flags		= ");
	print_hex32(tran_desc->flags);
	ffa_console_puts("	Handle		= ");
	print_hex64(tran_desc->handle);
	ffa_console_puts("	Tag		= ");
	print_hex64(tran_desc->tag);
	
	ffa_console_puts("\r\n");

	ffa_console_puts("	Endpoint Access Size	=");
	print_hex32(tran_desc->ep_mem_access_size);
	ffa_console_puts("	Endpoint Access Count	=");
	print_hex32(tran_desc->ep_mem_access_count);
	ffa_console_puts("	Endpoint Access Offset	=");
	print_hex32(tran_desc->ep_mem_access_offset);

	// parse and traverse throught the memroy access descriptors
	access_size = tran_desc->ep_mem_access_size;
	access_count = tran_desc->ep_mem_access_count;
	access_offset = tran_desc->ep_mem_access_offset;

	if (!access_count || access_size < sizeof(struct ffa_mem_region_access_attrs) ||
			access_offset > fragment_length ||
			access_count > (fragment_length - access_offset) / access_size)
	{
		ffa_console_puts("[SP] Invalid endpoint access descriptor layout\r\n");
		return FFA_LOCAL_ERR_BAD_RETURN;
	}
	
	regions = (const struct ffa_mem_region_access_attrs *)(base + access_offset);
	for (uint32_t i = 0; i < access_count; i++) {
		ffa_console_puts("\r\n	Endpoint Access Descriptor \r\n");
		
		ffa_console_puts("	Endpoint ID	= ");
		print_hex32(regions[i].perms.endpoint_id);
		ffa_console_puts("	Permissions	= ");
		print_hex32(regions[i].perms.perms);
		ffa_console_puts("	Flags		= ");
		print_hex32(regions[i].perms.flags);
		ffa_console_puts("	Composite Offset= ");
		print_hex32(regions[i].composite_offset);

		if (regions[i].perms.endpoint_id == exp_endpoint_id) {
			access = &regions[i];
			break;
		}
	}

	if (!access) {
		ffa_console_puts("[SP] No Access Descriptor for this SP\r\n");
		return FFA_LOCAL_ERR_BAD_RETURN;
	}

	// parse and traverse through the composite meory regions
	composite_offset = access->composite_offset;

	if (!composite_offset || composite_offset > fragment_length ||
			sizeof(*comp_region) > fragment_length - composite_offset)
	{
		ffa_console_puts("[SP] Invalid Composite Memory Region offset\r\n");
		return FFA_LOCAL_ERR_BAD_RETURN;
	}

	comp_region = (struct ffa_composite_mem_region *)(base + composite_offset);

	ffa_console_puts("\r\n	Composite Memory Region\r\n");
	ffa_console_puts("	Total Page Count	= ");
	print_hex32(comp_region->total_pg_count);
	ffa_console_puts("	Address range Count	= ");
	print_hex32(comp_region->addr_range_count);

	// parse and traverse through the constituent arrays
	if (!comp_region->addr_range_count) {
		ffa_console_puts("[SP] Composite region has no constituents\r\n");
		return FFA_LOCAL_ERR_BAD_RETURN;
	}

	uint32_t remaining = fragment_length - composite_offset - sizeof(*comp_region);

	if (comp_region->addr_range_count > (remaining / sizeof(struct ffa_mem_region_addr_range))) {
		ffa_console_puts("[SP] constituent array size exceeds response fragment\r\n");
		return FFA_LOCAL_ERR_BAD_RETURN;
	}

	constituents = comp_region->constituents;

	// parse and traverse through everyu constituent member
	for (uint32_t i = 0; i < comp_region->addr_range_count; i++) {
		ffa_console_puts("\r\n		Constituents\r\n");

		ffa_console_puts("			Address		= ");
		print_hex32(constituents[i].address);
		ffa_console_puts("			Page Count	= ");
		print_hex32(constituents[i].pg_count);
		ffa_console_puts("			Reserved	= ");
		print_hex32(constituents[i].reserved);

		if (!constituents[i].address || !constituents[i].pg_count) {
			ffa_console_puts("[SP] Invalid Constituent entry\r\n");
			return FFA_LOCAL_ERR_BAD_RETURN;
		}

		page_count_sum += constituents[i].pg_count;

		// our current setup shares only one page, so
		if (i == 0) {
			result->first_address = constituents[i].address;
			result->first_pg_count = constituents[i].pg_count;
		}
	}

	if (page_count_sum != comp_region->total_pg_count) {
		ffa_console_puts("[SP] Constituent Page Count mismatch\r\n");
		return FFA_LOCAL_ERR_BAD_RETURN;
	}

	result->total_pg_count = comp_region->total_pg_count;
	result->constituent_count = comp_region->addr_range_count;

	ffa_console_puts("Mapped Address: ");
	print_hex64(result->first_address);
	ffa_console_puts("Mapped Page Count: ");
	print_hex32(result->total_pg_count);

	return 0;
}


/* NOTE: this mem_transaction is being prepared for the RETRIEVE_REQ request of already shared page by Linux */
size_t prepare_tran_desc_for_retrieve(uint16_t sender_id, uint16_t my_id, uint32_t flags, uint64_t handle, uint64_t tag)
{
	struct ffa_mem_transaction *tran_desc;
	struct ffa_mem_region_access_attrs *attrs;
	
	void *tx_buffer = (void *)(uintptr_t)SP_TX_BUFFER_ADDR;
	memset(tx_buffer, 0, SP_RX_TX_BUFFER_SIZE);

	tran_desc = (struct ffa_mem_transaction *)tx_buffer;

	tran_desc->sender_id = sender_id;
	tran_desc->attributes = FFA_MEM_NORMAL |
				FFA_MEM_WRITE_BACK |
				FFA_MEM_INNER_SHAREABLE;
	tran_desc->flags = flags;
	tran_desc->handle = handle;
	tran_desc->tag = tag;

	tran_desc->ep_mem_access_count = 1;
	tran_desc->ep_mem_access_size = sizeof(*attrs);
	tran_desc->ep_mem_access_offset = sizeof(*tran_desc);


	attrs = (struct ffa_mem_region_access_attrs *)
		((uintptr_t)tx_buffer + tran_desc->ep_mem_access_offset);

	attrs->perms.endpoint_id = my_id;
	attrs->perms.perms = FFA_MEM_PERM_RO;
	attrs->perms.flags = 0;

	attrs->composite_offset = 0;

	size_t total_size = tran_desc->ep_mem_access_offset + 
		(tran_desc->ep_mem_access_size * tran_desc->ep_mem_access_count);

	ffa_console_puts("[SP] tran_desc size is ");
	print_hex32((uint32_t)total_size);
	
	return total_size;
	//return sizeof(*tran_desc) + sizeof(*attrs);
}

int process_retrieve_resp_descriptor(void *rx_buffer, uint32_t fragment_length,
		uint16_t my_id, struct ffa_retrieve_result *result)
{
	ffa_console_puts("[DEBUG] process_retrieve_resp_descriptor() called\r\n");
	ffa_console_puts("[SP] Fragment Length: ");
	print_hex32(fragment_length);

	int ret;

	asm volatile("dmb ish" ::: "memory");

	//dump_descriptor_diagnostics(rx_buffer);
	
	ret = parse_retrieve_response(rx_buffer, fragment_length, my_id, result);

	return ret;

}

/* this `Direct v2 Message` is from Linux EP with details of shared memory in its regs 
 *
 * Request
 * x4 : MAGIC for said request
 * x5 : OPCODE {MAP / UNMAP}
 * x6 : Global Handle 
 * x7 : Tag 
 *
 * Response:
 * x4 : MAGIC, should be UINT32_C(0x53505232)
 * */


static int verify_shared_mem_payload(uint64_t address);
static int stop_sharing_memory(uint16_t sender_id, uint16_t my_id,
		uint64_t handle, uint64_t tag);

#define FFA_SP_CMD_MAP_SHARED_MEM		0x11
#define FFA_SP_CMD_UNMAP_SHARED_MEM		0x12

// single shared memory state for retaining currently shared memory details
struct active_shared_memory {
	bool valid;
	bool stage1_mapped;
	uint16_t sender_id;

	uint64_t handle;
	uint64_t tag;
	uint64_t address;
	uint32_t page_count;
};

static struct active_shared_memory active_shared_mem;

int start_retrieval(uint16_t sender_id, uint16_t my_id, struct ffa_regs *msg)

{
	struct ffa_retrieve_result result = {0};
	uint32_t op;
	uint64_t handle, tag;
	size_t desc_size;
	int ret;
	
	op = msg->x[5];
	handle = msg->x[6];
	tag = msg->x[7];

	if (op == FFA_SP_CMD_MAP_SHARED_MEM) {
		ffa_console_puts("[SP] Linux requested SP to map memory it has shared\r\n");

		if (active_shared_mem.valid) {
			ffa_console_puts("[SP] A shared-memory transaction is alrady active\r\n");
			return FFA_RET_BUSY;
		}
		desc_size = prepare_tran_desc_for_retrieve(sender_id, my_id,
			FFA_MEM_FLAG_RETRIEVE_TYPE_SHARE, 
			handle, tag);
		
		ret = ffa_mem_retrieve_req(desc_size, my_id, &result);

		if (ret) {
			ffa_console_puts("[SP] Memory Retrieval failed \r\n");
			print_hex32((uint32_t)ret);
			return ret;
		} else {
			ffa_console_puts("[SP] ffa_mem_retrieve_req called properly\r\n");

			active_shared_mem = (struct active_shared_memory) {
				.valid = true,
				.stage1_mapped = false,
				.sender_id = sender_id,
				.handle = handle,
				.tag = tag,
				.address = result.first_address,
				.page_count = result.first_pg_count,
			};
		}

	} else if (op == FFA_SP_CMD_UNMAP_SHARED_MEM) {
		ffa_console_puts("[SP] Linux requested to unmap shared memory\r\n");

		ret = stop_sharing_memory(sender_id, my_id, handle, tag);

		return ret;
	}

	ffa_console_puts("[SP] Memory successfully retrieved\r\n");
	ffa_console_puts("[SP]  Mapped Address: ");
	print_hex64(result.first_address);

	// BUG: is Stage-1 translation enabled in our SP?
	uint64_t sctlr;

	asm volatile("mrs %0, SCTLR_EL1" : "=r"(sctlr));

	ffa_console_puts("[SP] SCTLR_EL1: ");
	print_hex32(sctlr);

	// create a stage-1 mapping with non-secure output address space
	ret = sp_mmu_map_ns_pages(result.first_address, result.first_pg_count);

	if (ret) {
		ffa_console_puts("[SP] Stage-1 NS mapping failed: ");
		print_hex32((uint32_t)ret);
		return ret;
	}
	ffa_console_puts("[SP] Stage-1 NS mapping installed\r\n");
	active_shared_mem.stage1_mapped = true;

	ret = verify_shared_mem_payload(result.first_address);
	if (ret)
		return ret;
		
	return 0;
}

// TEST: temp function, remove later
static int verify_shared_mem_payload(uint64_t address)
{
	// access the shared page for testing, if the Linux shared page is actual, like check the payload
	struct test_payload {
		uint32_t magic;
		uint32_t version;
		uint32_t values[4];
	};

	asm volatile("dsb ish" ::: "memory");
	
	volatile const struct test_payload *payload;
	payload = (volatile const struct test_payload *)(uintptr_t)address;
	
	ffa_console_puts("[SP] verifying the shared memory contents\r\n[SP] Payload Magic: ");
	print_hex32(payload->magic);
	ffa_console_puts("\r\n[SP] Payload Version: ");
	print_hex32(payload->version);

	ffa_console_puts("\r\n[SP] Payload Values :	\r\n");
	for (uint32_t i = 0; i < 4; i++) {
		print_hex32(payload->values[i]);
	}
	
	if (payload->magic != 0x33333333 ||
		payload->version != 0x1 ||
		payload->values[0] != 20 ||
		payload->values[1] != 21 ||
		payload->values[2] != 22 ||
		payload->values[3] != 23) {
		ffa_console_puts("[SP] Shared memory payload verification FAILED\r\n");
		return 1;
	}

	ffa_console_puts("[SP] Shared memory payload verification PASSED\r\n");
	return 0;
}

static int stop_sharing_memory(uint16_t sender_id, uint16_t my_id,
		uint64_t handle, uint64_t tag)
{
	int ret;

	if (!active_shared_mem.valid) {
		ffa_console_puts("[SP] No active shared-memory transaction\r\n");
		return FFA_LOCAL_ERR_BAD_RETURN;
	}
	if (active_shared_mem.sender_id != sender_id ||
		active_shared_mem.handle != handle ||
		active_shared_mem.tag != tag) {
		ffa_console_puts("[SP] Unmap request not same to the currently active sharing\r\n");
		return FFA_LOCAL_ERR_BAD_RETURN;
	}

	// unmap the stage-1 mappings first
	if (active_shared_mem.stage1_mapped) {
		ffa_console_puts("[SP] removing stage-1 mapping\r\n");

		ret = sp_mmu_unmap_ns_pages(active_shared_mem.address, active_shared_mem.page_count);
		if (ret) {
			ffa_console_puts("[SP] Stage-1 unmapping failed\r\n");
			print_hex32((uint32_t)ret);
			return ret;
		}
		active_shared_mem.stage1_mapped = false;
	}

	ffa_console_puts("[SP] Relinquishing shared memory to SPMC\r\n");

	ret = ffa_mem_relinquish(handle, my_id);

	if (ret) {
		ffa_console_puts("[SP] Could not relinquish shared memory\r\n");
		print_hex32((uint32_t)ret);
		return ret;
	}

	active_shared_mem = (struct active_shared_memory){0};

	ffa_console_puts("[SP] Shared-memory unmapped and relinquished\r\n");
	return 0;
}
