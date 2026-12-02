/* FF-A ABI Definitions */

#ifndef FFA_ABI_H
#define FFA_ABI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* application payload protocol for Indirect Messaging */
#define SP_RX_BUFFER_ADDR	0x07700000ULL
#define SP_TX_BUFFER_ADDR	0x07701000ULL

// TODO: this we get from the features query so use that value instead of static variable
#define SP_RX_TX_BUFFER_SIZE	4096U

/* Generic FF-A function IDs */
#define FFA_FID_ERROR			UINT32_C(0x84000060)
#define FFA_FID_SUCCESS			UINT32_C(0x84000061)
#define FFA_FID_SUCCESS_64		UINT32_C(0xc4000061)
#define FFA_FID_INTERRUPT		UINT32_C(0x84000062)
#define FFA_FID_VERSION			UINT32_C(0x84000063)
#define FFA_FID_FEATURES		UINT32_C(0x84000064)

/* FF-A Version */
#define FFA_VERSION_1_0			UINT32_C(0x00010000)
#define FFA_VERSION_1_1			UINT32_C(0x00010001)
#define FFA_VERSION_1_2			UINT32_C(0x00010002)
#define FFA_VERSION_1_3			UINT32_C(0x00010003)

#define FFA_VERSION_MAJOR(v)		(((v) >> 16) & 0x7fff)
#define FFA_VERSION_MINOR(v)		((v) & 0xffff)

/* Discovery FF-A function IDs */
#define FFA_FID_PARTITION_INFO_GET	UINT32_C(0x84000068)
#define FFA_FID_ID_GET			UINT32_C(0x84000069)
#define FFA_FID_SPM_ID_GET		UINT32_C(0x84000085)
#define FFA_FID_PARTITION_INFO_GET_REGS_64 \
					UINT32_C(0xC400008B)

/* Scheduling - Execution FF-A function IDs */
#define FFA_FID_MSG_POLL		UINT32_C(0x8400006A)
#define FFA_FID_MSG_WAIT		UINT32_C(0x8400006B)
#define FFA_FID_YIELD			UINT32_C(0x8400006C)
#define FFA_FID_RUN			UINT32_C(0x8400006D)

/* Buffer management FF-A function IDs */
#define FFA_FID_RX_RELEASE		UINT32_C(0x84000065)

#define FFA_FID_RXTX_MAP_32		UINT32_C(0x84000066)
#define FFA_FID_RXTX_MAP_64		UINT32_C(0xC4000066)

#define FFA_FID_RXTX_UNMAP		UINT32_C(0x84000067)

/* Messaging FF-A function IDs */
#define FFA_FID_MSG_SEND		UINT32_C(0x8400006E)

#define FFA_FID_MSG_SEND_DIRECT_REQ_32	UINT32_C(0x8400006F)
#define FFA_FID_MSG_SEND_DIRECT_RESP_32	UINT32_C(0x84000070)

#define FFA_FID_MSG_SEND_DIRECT_REQ2_64	UINT32_C(0xC400008D)
#define FFA_FID_MSG_SEND_DIRECT_RESP2_64 \
					UINT32_C(0xC400008E)
#define FFA_FID_MSG_SEND2		UINT32_C(0x84000086)

/* Memory Management FF-A function IDs */
#define FFA_FID_MEM_DONATE_32		UINT32_C(0x84000071)
#define FFA_FID_MEM_DONATE_64		UINT32_C(0xC4000071)

#define FFA_FID_MEM_LEND_32		UINT32_C(0x84000072)
#define FFA_FID_MEM_LEND_64		UINT32_C(0xC4000072)

#define FFA_FID_MEM_SHARE_32		UINT32_C(0x84000073)
#define FFA_FID_MEM_SHARE_64		UINT32_C(0xC4000073)

#define FFA_FID_MEM_RETRIEVE_REQ_32	UINT32_C(0x84000074)
#define FFA_FID_MEM_RETRIEVE_REQ_64	UINT32_C(0xC4000074)

#define FFA_FID_MEM_RETRIEVE_RESP	UINT32_C(0x84000075)
#define FFA_FID_MEM_RELINQUISH		UINT32_C(0x84000076)
#define FFA_FID_MEM_RECLAIM		UINT32_C(0x84000077)

#define FFA_FID_MEM_OP_PAUSE		UINT32_C(0x84000078)
#define FFA_FID_MEM_OP_RESUME		UINT32_C(0x84000079)

#define FFA_FID_MEM_FRAG_RX		UINT32_C(0x8400007A)
#define FFA_FID_MEM_FRAG_TX		UINT32_C(0x8400007B)


/* Notifications FF-A function IDs */
#define FFA_FID_NOTIFICATION_BITMAP_CREATE \
					UINT32_C(0x8400007D)

#define FFA_FID_NOTIFICATION_BITMAP_DESTROY \
					UINT32_C(0x8400007E)

#define FFA_FID_NOTIFICATION_BIND	UINT32_C(0x8400007F)
#define FFA_FID_NOTIFICATION_UNBIND	UINT32_C(0x84000080)
#define FFA_FID_NOTIFICATION_SET	UINT32_C(0x84000081)
#define FFA_FID_NOTIFICATION_GET	UINT32_C(0x84000082)

#define FFA_FID_NOTIFICATION_INFO_GET_32 \
					UINT32_C(0x84000083)

#define FFA_FID_NOTIFICATION_INFO_GET_64 \
					UINT32_C(0xC4000083)

#define FFA_NOTIFICATION_GET_SPM_FRAMEWORK \
					(1U << 2)
#define FFA_NOTIFICATION_RX_BUFFER_FULL \
					(1U << 0)

#define FFA_NOTIFICATION_GET_HYP_FRAMEWORK \
					(1U << 3)

/* FFA_NOTIFICATION_GET input flags */
#define FFA_NOTIFICATION_GET_FLAG_SP_BITMAP	(1U << 0)
#define FFA_NOTIFICATION_GET_FLAG_VM_BITMAP	(1U << 1)
#define FFA_NOTIFICATION_GET_FLAG_SPM_BITMAP	(1U << 2)
#define FFA_NOTIFICATION_GET_FLAG_HYP_BITMAP	(1U << 3)

/* FFA_FEATURES feature IDs */
#define FFA_FEATURE_NOTIFICATION_PENDING_INTERRUPT \
					UINT32_C(0x1)
#define FFA_FEATURE_SCHEDULE_RECEIVER_INTERRUPT \
					UINT32_C(0x2)
#define FFA_FEATURE_MANAGED_EXIT_INTERRUPT \
					UINT32_C(0x3)
#define FFA_FEATURE_NOTIFICATION_FEATURES \
					UINT32_C(0x4)

#define FFA_FEATURE_VM_PER_VCPU_NOTIFICATIONS_UNSUPPORTED \
					(1U << 0)
#define FFA_FEATURE_SP_PER_VCPU_NOTIFICATIONS_UNSUPPORTED \
					(1U << 1)
#define FFA_FEATURE_NOTIFICATIONS_VM_COUNT_SHIFT \
					2U
#define FFA_FEATURE_NOTIFICATIONS_SP_COUNT_SHIFT \
					11U
#define FFA_FEATURE_NOTIFICATIONS_VM_COUNT_MASK \
					UINT32_C(0x1ff) << FFA_FEATURE_NOTIFICATIONS_VM_COUNT_SHIFT
#define FFA_FEATURE_NOTIFICATIONS_SP_COUNT_MASK \
					UINT32_C(0x1ff) << FFA_FEATURE_NOTIFICATIONS_SP_COUNT_SHIFT
#define FFA_FEATURE_NOTIFICATIONS_BASE_COUNT \
					64U

/*#define FFA_FEATURE_NOTIFICATIONS_VM_COUNT(props) \
	(props & (UINT32_C(0x1ff) << 2U))
*/

/* Miscellaneous FF-A interfaces function IDs */
#define FFA_FID_CONSOLE_LOG_32		UINT32_C(0x8400008A)
#define FFA_FID_CONSOLE_LOG_64		UINT32_C(0xC400008A)

#define FFA_FID_SECONDARY_EP_REGISTER \
					UINT32_C(0x84000087)

#define FFA_FID_MEM_PERM_GET_64		UINT32_C(0xC4000088)
#define FFA_FID_MEM_PERM_SET_64		UINT32_C(0xC4000089)

/* FF-A Return Codes */
#define FFA_RET_SUCCESS			0
#define FFA_RET_NOT_SUPPORTED		(-1)
#define FFA_RET_INVALID_PARAMETERS	(-2)
#define FFA_RET_NO_MEMORY		(-3)
#define FFA_RET_BUSY			(-4)
#define FFA_RET_INTERRUPTED		(-5)
#define FFA_RET_DENIED			(-6)
#define FFA_RET_RETRY			(-7)
#define FFA_RET_ABORTED			(-8)
#define FFA_RET_NO_DATA			(-9)
#define FFA_RET_NOT_READY		(-10)

/* FFA_RXTX_MAP function properties */
#define FFA_RXTX_PAGE_SIZE		4096U
#define FFA_RXTX_MIN_SZ_MASK		UINT32_C(0x3)
#define FFA_RXTX_MAX_PAGES_MASK		UINT32_C(0xffff0000)
#define FFA_RXTX_MAX_PAGES_SHIFT	16

#define FFA_RXTX_MIN_SZ_4K		0x0
#define FFA_RXTX_MIN_SZ_64K		0x1
#define FFA_RXTX_MIN_SZ_16K		0x2

/* Local Runtime Errors */
#define FFA_LOCAL_ERR_NOT_INITIALIZED   (-1000)
#define FFA_LOCAL_ERR_BAD_VERSION       (-1001)
#define FFA_LOCAL_ERR_BAD_RETURN	(-1002)


/* HVC conduit, so paravirtualized interfaces for hafnium/SPMC */
#define HF_INTERRUPT_GET		UINT32_T(0xff04)

#define HF_NOTIFICATION_PENDING_INTID	UINT32_C(5)
#define HF_INVALID_INTID		UINT32_MAX

#define FFA_NOTIFICATION_FLAG_PER_VCPU  (1U << 0)
#define FFA_NOTIFICATION_FLAG_DELAY_SCHED_RECV_INTERRUPT \
					(1U << 1)

uint32_t hf_interrupt_get(void);

/* FF-A Call Registers for SMC calls
 * for FF-A 1.2 direct msg as it uses x0 - x17
 * */
#define FFA_REG_COUNT 18
struct ffa_regs {
	uint64_t x[FFA_REG_COUNT];
};

/* FF-A Indirect Messaging Header 
 *
 * as per FF-A, the payload begins at offset 40, just as the header ends,
 * i.e. the header's size is fixed by firmware specification itself */
struct ffa_indirect_msg_header {
	uint32_t flags;
	uint32_t reserved0;
	uint32_t offset;
	uint32_t sender_receiver_id;
	uint32_t size;
	uint32_t reserved1;
	uint8_t uuid[16];
};

_Static_assert(sizeof(struct ffa_indirect_msg_header) ==  40,
		"Invalid FF-A Indirect Message Header Size");

struct ffa_notifications_capabilities {
	int bind_status;
	int unbind_status;
	int get_status;
	int set_status;
	int sri_status;
	int npi_status;
	uint32_t npi_intid;
	uint32_t sri_intid;
	int notification_properties_status;
	uint32_t notification_properties;
	bool vm_per_vcpu_notifications_supported;
	bool sp_per_vcpu_notifications_supported;
	uint16_t vm_notification_count;
	uint16_t sp_notification_count;
};

struct ffa_notification_state {
	uint64_t sp_notifications;
	uint64_t vm_notifications;
	uint32_t spm_framework_notifications;
	uint32_t hyp_framework_notifications;
};

/* FF-A SMC Call - C implementation */
void ffa_smc(struct ffa_regs* regs);

/* FF-A SMC Call - ASM implementation */
void ffa_smc_call(struct ffa_regs* regs);

int ffa_check_success(struct ffa_regs *regs);

int ffa_get_id(uint16_t *id);

/* FF-A Console Logging Helpers */
bool ffa_console_log_available(void);

bool ffa_console_puts(const char *str);
bool ffa_console_puts_32(const char *str);

int ffa_init(uint32_t requested_version);
int ffa_init_from_manifest(uint32_t manifest_version);

int ffa_features(uint32_t fid, uint32_t input_properties,
		uint32_t *props_1, uint32_t *props_2);

bool ffa_function_supported(uint32_t function_id);

// RxTx related operations for Indirect Messaging
int ffa_rxtx_get_limits(uint32_t *min_size, uint32_t* max_size);

int ffa_rx_release(void);

int ffa_notification_get_spm_framework(
	uint16_t endpoint_id,
	uint16_t vcpu_id,
	uint32_t *bitmap);

int ffa_notification_get_hyp_framework(
	uint16_t endpoint_id,
	uint16_t vcpu_id,
	uint32_t *bitmap);

int ffa_msg_send2(
	void *tx_buffer,
	size_t tx_buffer_size,
	uint16_t sender_id,
	uint16_t receiver_id,
	const uint8_t uuid[16],
	const void *payload,
	size_t payload_size);

int ffa_notification_capabilities_get(
		struct ffa_notifications_capabilities *caps);

int ffa_notification_bind(uint16_t sender_id, uint16_t receiver_id,
		bool per_vcpu, uint64_t bitmap);

int ffa_notification_unbind(uint16_t sender_id, uint16_t receiver_id,
		uint64_t bitmap);

int ffa_notification_set(uint16_t sender_id, uint16_t receiver_id,
		bool per_vcpu, uint16_t receiver_vcpu_id,
		bool delay_sri, uint64_t bitmap);

int ffa_notification_get(uint16_t receiver_id, uint16_t receiver_vcpu_id,
		uint32_t flags, struct ffa_notification_state *state);

struct ffa_memory_capabilities {
	bool donate;
	bool dyn_buf_support_donate;
	bool lend;
	bool dyn_buf_support_lend;
	bool share;
	bool dyn_buf_support_share;
	bool retrieve_req;
	bool dyn_buf_support_retrieve_req;
	bool get_sec_state_in_retrieve_req;
	bool hypervisor_retrieval_req;
	uint8_t outstanding_retrievals;
	bool retrieve_resp;
	bool reclaim;
	bool relinquish;
	bool perm_get;
	bool perm_set;
};

struct ffa_retrieve_result {
	uint64_t first_address;
	uint32_t first_pg_count;
	uint32_t total_pg_count;
	uint32_t constituent_count;
};

struct ffa_mem_relinquish_desc {
	uint64_t handle;
	uint32_t flags;
	uint32_t endpoint_count;

	uint16_t endpoint_array[];
};

_Static_assert(offsetof(struct ffa_mem_relinquish_desc, endpoint_array) == 16,
		"Invalid FFA_MEM_RELINQUISH descriptor layout");

int ffa_memory_capabilities_get(struct ffa_memory_capabilities *caps);

int ffa_mem_retrieve_req(uint64_t desc_size, uint16_t my_id, struct ffa_retrieve_result *result);

int process_retrieve_resp_descriptor(void *rx_buffer, uint32_t fragment_length,
		uint16_t my_id, struct ffa_retrieve_result *result);

int start_retrieval(uint16_t sender_id, uint16_t my_id, struct ffa_regs *msg);

int ffa_mem_relinquish(uint64_t handle, uint16_t borrower_id);

/* Helper Functions - not ffa'asbi - TODO: relocate to different header */
void print_hex32(uint32_t value);
void print_hex16(uint16_t value);
void print_hex64(uint64_t value);

void *memset(void *dest, int value, size_t count);

#endif
