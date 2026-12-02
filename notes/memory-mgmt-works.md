## Dev Notes:

> A memory region when used in ABI calls between FF-A endpoints, has several properties, including permissions. They are:
	1. `Instruction and Data Access Permissions` -> describing the type of accesses permitted on the region (RO, RW, X or Xn)
	2. `Memory region Attributes` -> which describe and control the memory type (device, normal, etc), accesses to caches, shareability
	of the memory region, etc.


> The mechanism prescribed by FF-A specification for maintaining this kind of 1:1 relationship between an endpoint and the permissions
associated with memory region it accesses, is the usage of this `Endpoint Memory Access Descriptor` data structure.
[see Sec 1.10 and table 1.16 in FFA Memory Management Protocol Doc]
This said data structure is used in all memory mgmt transactions, rather than being used as standalone, as in this data structure, 
there is the `composite memory region desc offset` referencing the composite region and using these permissions for the endpoint.
Meaning, this way different endpoints can have access to the same memory region, but with different set of permissions and accesses.

> `Instruction and Data Access Permissions`
	> `Instruction Access Permissions Usage`

	> `Data Access Permissions Usage`


> `Memory Region Attributes` -> these are specified by an endpoint accessing a memory region. They are:
	1. `Memory Security State` -> Secure or Non-Secure
	2. `Memory Type` -> Device or Normal
		"Device" memory type could be:
			a. "Device-nGnRnE"
			b. "Device-nGnRE"
			c. "Device-nGRE"
			d. "Device-GRE"
	3. `Cacheability Attribute` -> could be "Non-cacheable" or "Write-Back Cacheable"
	4. `Shareability Attribute` -> could be one of the following:
		a. "Non-shareable"
		b. "Outer Shareable"
		c. "Inner Shareable"
  [check table 1.18 in FFA Memory Management Protocol Doc for BITWISE feature setting of the above]

[DEV NOTE: these are all implemented in code for the 16-bit `attributes` field of `struct ffa_mem_transaction`]
