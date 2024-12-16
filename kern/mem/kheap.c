#include "kheap.h"

#include <inc/memlayout.h>
#include <inc/dynamic_allocator.h>
#include "memory_manager.h"
#define MAX_ALLOCATIONS 200000

struct AllocationEntry {
    uint32 address;
    uint32 size;
    LIST_ENTRY(AllocationEntry) prev_next_info;
};
struct AllocationEntry AllEntries[MAX_ALLOCATIONS];
LIST_HEAD(Allocation_List, AllocationEntry);

struct
{
	struct Allocation_List allocation_table;
	struct spinlock allocationlock;
	uint32 count;
}AllAllocation;

bool add_allocation(uint32 address, uint32 size, struct AllocationEntry* elem) {

    if (AllAllocation.count >= MAX_ALLOCATIONS) {
        return (1!=1);
    }
    struct AllocationEntry* entry = &AllEntries[AllAllocation.count];
    entry->address = address;
    entry->size = size;
    if (elem != NULL) {
        LIST_INSERT_AFTER(&AllAllocation.allocation_table, elem, entry);
    } else {
        LIST_INSERT_HEAD(&AllAllocation.allocation_table, entry);
    }
    AllAllocation.count++;
    return (1==1);
}

struct AllocationEntry* get_allocation(uint32 address) {
	struct AllocationEntry* entry;
	LIST_FOREACH (entry, &AllAllocation.allocation_table){
		if(entry->address == address){
			return entry;
		}
	}
	return NULL;
}

uint32 get_allocation_size(uint32 address) {
	struct AllocationEntry* entry = get_allocation(address);
	if (entry != NULL){
		return entry->size;
	}
	return 0;
}

void remove_allocation(uint32 address) {
	struct AllocationEntry* entry = get_allocation(address);
	LIST_REMOVE(&AllAllocation.allocation_table,entry);
}
//Initialize the dynamic allocator of kernel heap with the given start address, size & limit
//All pages in the given range should be allocated
//Remember: call the initialize_dynamic_allocator(..) to complete the initialization
//Return:
//	On success: 0
//	Otherwise (if no memory OR initial size exceed the given limit): PANIC
int initialize_kheap_dynamic_allocator(uint32 daStart, uint32 initSizeToAllocate, uint32 daLimit)
{
	if ((daStart+initSizeToAllocate) > daLimit) {
	        panic("break exceeds the limit");
	}
    kheap_start = (uint32*)daStart;
    kheap_break = (uint32*)(daStart + initSizeToAllocate);
    kheap_limit = (uint32*)daLimit;
    struct FrameInfo* fi = NULL;
    uint32* k_start = (uint32*)daStart;
    for (; k_start < kheap_break; k_start += PAGE_SIZE) {
        fi = NULL;
        int ret = allocate_frame(&fi);
        if (ret != 0) {
            panic("no memory to allocate the frame");
        }
        fi->VA = (uint32) k_start;
        map_frame(ptr_page_directory, fi, (uint32)k_start, PERM_WRITEABLE);
    }
	LIST_INIT(&AllAllocation.allocation_table) ;
	init_spinlock(&AllAllocation.allocationlock, "allocation lock");
    initialize_dynamic_allocator(daStart, initSizeToAllocate);
    return 0;
}

void* sbrk(int numOfPages)
{
    if (numOfPages == 0) {
        return (void*)kheap_break;
    }
    uint32* new_break = (uint32*)((numOfPages * PAGE_SIZE) + (uint32)kheap_break);
    if (new_break > kheap_limit) {
            return (void*)-1;
    }
    if (numOfPages > 0){
    struct FrameInfo* fi = NULL;
    uint32* old_break = kheap_break;
    for (int i = 0; i < numOfPages; i++) {
    	fi = NULL;
        int ret = allocate_frame(&fi);
        if (ret != 0) {
        	return (void*)-1;
        }
        fi->VA = (uint32) old_break;
        map_frame(ptr_page_directory, fi, (uint32)old_break, PERM_WRITEABLE);
        old_break += PAGE_SIZE;
    }
    kheap_break = new_break;
    return (void*)(old_break - (numOfPages * PAGE_SIZE));
}
    return (void*)-1;
}

//TODO: [PROJECT'24.MS2 - BONUS#2] [1] KERNEL HEAP - Fast Page Allocator

//TODO: [PROJECT'24.MS2 - BONUS#2] [1] KERNEL HEAP - Fast Page Allocator
void* kmalloc(unsigned int size) {
	acquire_spinlock(&AllAllocation.allocationlock);
    if (size < DYN_ALLOC_MIN_BLOCK_SIZE)
        size = DYN_ALLOC_MIN_BLOCK_SIZE;

    uint32 page_start_range = (uint32)((uint32) kheap_limit + PAGE_SIZE);
    uint32 page_end_range = KERNEL_HEAP_MAX;
    uint32 size_page_allocator = page_end_range - page_start_range;

    if (isKHeapPlacementStrategyFIRSTFIT() && size <= DYN_ALLOC_MAX_BLOCK_SIZE) {
        uint32* blk = alloc_block_FF(size);
        release_spinlock(&AllAllocation.allocationlock);
        return (void*) blk;
    }
    else if (size > DYN_ALLOC_MAX_BLOCK_SIZE && size < KERNEL_HEAP_MAX) {
        uint32 sizeOfPages = ROUNDUP(size, PAGE_SIZE);
        int numOfPages = sizeOfPages / PAGE_SIZE;

        if (sizeOfPages > size_page_allocator) {
        	release_spinlock(&AllAllocation.allocationlock);
            return NULL;
        };
        uint32 page_adr = page_start_range;
        int free_page_count = 0;
        bool found = (1!=1);
        uint32 first_free_page = page_adr;
        uint32* ptr_page_table = NULL;
        struct FrameInfo* ptr_frame = get_frame_info(ptr_page_directory, page_adr, &ptr_page_table);
        if (ptr_frame == NULL || ptr_frame->references == 0) {
        	struct AllocationEntry* first = LIST_FIRST(&AllAllocation.allocation_table);
        	uint32 free_page = KERNEL_HEAP_MAX;
        	if (first != NULL){
        		free_page = first->address;
        	}
        	if(((free_page - page_adr) / PAGE_SIZE) >= numOfPages){
        		found = (1==1);
        		first_free_page = page_adr;
        	}
        }
        struct AllocationEntry* first_entry = NULL;
        struct AllocationEntry* entry;

        if (!found){
            LIST_FOREACH (entry, &AllAllocation.allocation_table){
            	struct AllocationEntry* next_entry = LIST_NEXT(entry);
                page_adr = entry->address + ROUNDUP(entry->size, PAGE_SIZE);
                if (next_entry != NULL){
                	page_end_range = next_entry->address;
                }else{
                	page_end_range = KERNEL_HEAP_MAX;
                }
                if(((page_end_range - page_adr) / PAGE_SIZE) >= numOfPages){
                	first_entry = entry;
                	first_free_page = page_adr;
                	break;
                }else if(page_end_range == KERNEL_HEAP_MAX){
                	release_spinlock(&AllAllocation.allocationlock);
                	return NULL;
                }
            }
        }
        //release_spinlock(&AllAllocation.allocationlock);
        uint32 page_current_adr = first_free_page;
        for (int i = 0; i < numOfPages; ++i) {
            struct FrameInfo* fi = NULL;
            if (allocate_frame(&fi) != 0 || fi == NULL) {
                for (int j = 0; j < i; ++j) {
                    unmap_frame(ptr_page_directory, first_free_page + (j * PAGE_SIZE));
                }
                release_spinlock(&AllAllocation.allocationlock);
                return NULL;
            }
            fi->VA = page_current_adr;
            map_frame(ptr_page_directory, fi, page_current_adr, PERM_WRITEABLE | PERM_PRESENT);
            page_current_adr += PAGE_SIZE;
        }
        void* virtual_address = (void*)ROUNDDOWN(first_free_page, PAGE_SIZE);
        if (virtual_address && add_allocation((uint32)virtual_address, size, first_entry)) {
        	release_spinlock(&AllAllocation.allocationlock);
        	return virtual_address;
        }
    }
    release_spinlock(&AllAllocation.allocationlock);
    return NULL;
}
void kfree(void* virtual_address) {
    if (!virtual_address) return;
    acquire_spinlock(&AllAllocation.allocationlock);
    uint32 address = (uint32)virtual_address;
    uint32 alloc_size = get_allocation_size(address);

    if (alloc_size == 0 && (uint32)virtual_address < (uint32)kheap_break) {
        free_block(virtual_address);
        release_spinlock(&AllAllocation.allocationlock);
        return;
    }else if(alloc_size > 0 && (uint32)virtual_address >= (uint32)kheap_limit+PAGE_SIZE){
    	int numOfPages = (alloc_size + PAGE_SIZE - 1) / PAGE_SIZE;
    	    for (int i = 0; i < numOfPages; ++i) {
    	        uint32* ptr_page_table = NULL;
    	        struct FrameInfo* ptr_frame = get_frame_info(ptr_page_directory, address, &ptr_page_table);

    	        if (ptr_frame != NULL) {
    	            ptr_frame->VA = 0;
    	            free_frame(ptr_frame);
    	            unmap_frame(ptr_page_directory, address);
    	        }

    	        address += PAGE_SIZE;
    	    }

    	    remove_allocation((uint32)virtual_address);
    }
    release_spinlock(&AllAllocation.allocationlock);
}
unsigned int kheap_physical_address(unsigned int virtual_address)
{
	//TODO: [PROJECT'24.MS2 - #05] [1] KERNEL HEAP - kheap_physical_address
	// Write your code here, remove the panic and write your code
	//	panic("kheap_physical_address() is not implemented yet...!!");

	//return the physical address corresponding to given virtual_address
	//refer to the project presentation and documentation for details
	uint32* ptr_table;
	get_page_table(ptr_page_directory,virtual_address,&ptr_table);
	uint32 index= PTX(virtual_address);
	if(ptr_table[index] & PERM_PRESENT){
    uint32 pa = ptr_table[index] & 0xFFFFF000;
    uint32 offset = PGOFF(virtual_address);
    return pa + offset;
	}
	return 0;
	//EFFICIENT IMPLEMENTATION ~O(1) IS REQUIRED ==================
}
unsigned int kheap_virtual_address(unsigned int physical_address)
{
	//TODO: [PROJECT'24.MS2 - #06] [1] KERNEL HEAP - kheap_virtual_address
	// Write your code here, remove the panic and write your code
	//	panic("kheap_virtual_address() is not implemented yet...!!");

	//return the virtual address corresponding to given physical_address
	//refer to the project presentation and documentation for details
	uint32 offset = physical_address & 0xFFF;
	struct FrameInfo* pa_frame = to_frame_info(physical_address);
	if (pa_frame == NULL){
		return 0;
	}
	uint32 virtual_base = pa_frame->VA;
	if (virtual_base == 0){
		return 0;
	}
	uint32 virtual_address = virtual_base + offset;
	return virtual_address;
	//EFFICIENT IMPLEMENTATION ~O(1) IS REQUIRED ==================
}
//=================================================================================//
//============================== BONUS FUNCTION ===================================//
//=================================================================================//
// krealloc():
//	Attempts to resize the allocated space at "virtual_address" to "new_size" bytes,
//	possibly moving it in the heap.
//	If successful, returns the new virtual_address, if moved to another loc: the old virtual_address must no longer be accessed.
//	On failure, returns a null pointer, and the old virtual_address remains valid.

//	A call with virtual_address = null is equivalent to kmalloc().
//	A call with new_size = zero is equivalent to kfree().

void *krealloc(void *virtual_address, uint32 new_size)
{
	if(virtual_address == NULL && new_size > 0){
		return kmalloc(new_size);
	}else if(virtual_address != NULL && new_size == 0){
		kfree(virtual_address);
		return NULL;
	}else if(virtual_address != NULL && new_size > 0){
		if((uint32)virtual_address < (uint32)kheap_limit &&new_size <= DYN_ALLOC_MAX_BLOCK_SIZE ){
			return realloc_block_FF(virtual_address , new_size);
		}else if((uint32)virtual_address < (uint32)kheap_limit &&new_size > DYN_ALLOC_MAX_BLOCK_SIZE){
			uint32* y = kmalloc(new_size);
			uint32* x= NULL;
			if(y){
				x=memcpy(y,virtual_address,(get_block_size(virtual_address)-8));
				free_block(virtual_address);
			}
			return x;
		}else if((uint32)virtual_address >= (uint32)kheap_limit+PAGE_SIZE &&new_size <= DYN_ALLOC_MAX_BLOCK_SIZE){
			uint32* y = alloc_block_FF(new_size);
			uint32* x= NULL;
			if(y){
					x=memcpy(y,virtual_address,get_allocation_size((uint32)virtual_address));
					kfree(virtual_address);
				}
					return x;

		}else if((uint32)virtual_address >= (uint32)kheap_limit+PAGE_SIZE &&new_size > DYN_ALLOC_MAX_BLOCK_SIZE){
			int x = ROUNDUP(new_size,PAGE_SIZE);
			int remain_size  = 0;
			if(x > get_allocation_size((uint32)virtual_address)){
				remain_size = x- get_allocation_size((uint32)virtual_address);
			}else{
				remain_size = get_allocation_size((uint32)virtual_address)-x;
			}
			uint32 num_of_pages_to_add_or_remove = ROUNDUP(remain_size,PAGE_SIZE)/PAGE_SIZE;
			uint32 num_of_pages_old = ROUNDUP(get_allocation_size((uint32)virtual_address),PAGE_SIZE)/PAGE_SIZE;
			struct AllocationEntry* old_alloc = get_allocation((uint32)virtual_address);
			uint32 size =(uint32)get_allocation_size((uint32)virtual_address);
			if(x > get_allocation_size((uint32)virtual_address)){
				struct AllocationEntry* next_alloc = LIST_NEXT(old_alloc);
				uint32 size_between = (uint32)next_alloc->address - (uint32)old_alloc->address - size;
				if(remain_size <= size_between){

					uint32 page_current_adr = old_alloc->address + size;
					for (int i = 0; i < num_of_pages_to_add_or_remove; ++i) {
					            struct FrameInfo* fi = NULL;
					            if (allocate_frame(&fi) != 0 || fi == NULL) {
					                for (int j = 0; j < i; ++j) {
					                    unmap_frame(ptr_page_directory, page_current_adr + (j * PAGE_SIZE));
					                }
					                return NULL;
					            }
					            fi->VA = page_current_adr;
					            map_frame(ptr_page_directory, fi, page_current_adr, PERM_WRITEABLE | PERM_PRESENT);
					            page_current_adr += PAGE_SIZE;
					        }
					old_alloc->size = x;
					return (void*)old_alloc->address;
				}else{
					uint32* y = kmalloc(x);
					uint32* x= NULL;
					if(y){
						x=memcpy(y,virtual_address,get_allocation_size((uint32)virtual_address));
						kfree(virtual_address);
					}
					return y;
				}
			}else if(x < (uint32)get_allocation_size((uint32)virtual_address)){
				uint32 address = (uint32)virtual_address+x;
				for (int i = 0; i < num_of_pages_to_add_or_remove; ++i) {
				        uint32* ptr_page_table = NULL;
				        struct FrameInfo* ptr_frame = get_frame_info(ptr_page_directory, address, &ptr_page_table);
				        if (ptr_frame != NULL) {
				            ptr_frame->VA = 0;
				            free_frame(ptr_frame);
				            unmap_frame(ptr_page_directory, address);
				        }

				        address += PAGE_SIZE;
				    }
				old_alloc->size = x;
				return virtual_address;
			}else if(new_size == (uint32)get_allocation_size((uint32)virtual_address)){
				return virtual_address;
			}
		}
	}
	return NULL;
}
