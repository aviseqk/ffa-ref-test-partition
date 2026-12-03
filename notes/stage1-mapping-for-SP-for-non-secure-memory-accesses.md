
## Hafnium (or Arm's Secure Virtualization) states the following about the PE MMU configuration, in case of S-EL1 SP
	> With Stage-1 disabled, Stage-2 receives a Secure IPA.
	> With Stage-1 enabled, Stage-2 can receive either a Secure IPA or a Non-secure IPA.
	> Stage-2 translations for the Non-secure IPA space access the Non-secure PA space.
	> Stage-2 translation table walks for the Non-secure IPA space use the Secure PA space.
	> Hafnium uses the same set of Stage-2 page tables for the Secure and Non-secure IPA regions within an SP
	> the NS attribute in the Stage-1 descriptors determines which IPA space is used

So, this led us to the immediate requirement of enabling MMU in our SP memory management. As when we try to access the Linux's
shared memory, and with MMU disabled, Hafnium by default uses the Secure IPA address and thus the Secure PA space, but the said
memory IPA is not mapped to that non secure PA, thus creating a stage-2 translation fault when accessing linux's shared memory

`WARNING: Stage-2 page fault: pc=0x7003da0, vmid=0x8001, vcpu=0, vaddr=0x882a7f000, ipaddr=0x882a7f000, mode=0x1 0xe1`

### RESOLVE: 
We install a page-table management facility for NS pages and enable MMU translation, keeping the SP image and the SP's
RX/TX Buffers as still Secure IPA pages but for memory shared via Linux or such endpoint, we establish a Non-Secure 
mapping within our SP, and then use that Non-Secure IPA with the NS bit set, to access the Non-Secure PA memory.


[https://hafnium.docs.trustedfirmware.org/en/latest/secure-partition-manager/secure-partition-manager.html#pe-mmu-configuration]

### IMPLEMENTATION DETAILS:
-> This right now, is a pretty manual setup for mapping pages and tables, wherein a single page can be mapped using the said functions,
in a LATER TODO a lot of interface creation and standardisation will be done.
