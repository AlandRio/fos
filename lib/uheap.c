#include <inc/lib.h>

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//=============================================
// [1] CHANGE THE BREAK LIMIT OF THE USER HEAP:
//=============================================
/*2023*/
void* sbrk(int increment)
{
	return (void*) sys_sbrk(increment);
}
//=================================
// [2] ALLOCATE SPACE IN USER HEAP:
//=================================
uint16 page_perms[NUM_OF_UHEAP_PAGES] = {0};
void* malloc(uint32 size)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	if (size == 0) return NULL ;
	//==============================================================
	//TODO: [PROJECT'24.MS2 - #12] [3] USER HEAP [USER SIDE] - malloc()
	// Write your code here, remove the panic and write your code
	//panic("malloc() is not implemented yet...!!");
	uint32 page_start_range = (uint32)((uint32) myEnv->uheap_limit + PAGE_SIZE);
	uint32 page_end_range = USER_HEAP_MAX;
	uint32 size_page_allocator = page_end_range - page_start_range;
	if (size <= DYN_ALLOC_MAX_BLOCK_SIZE) {
	    return alloc_block_FF(size);
	}
	else if(sys_isUHeapPlacementStrategyFIRSTFIT() && size > DYN_ALLOC_MAX_BLOCK_SIZE && size < USER_HEAP_MAX){
		uint32 sizeOfPages = ROUNDUP(size, PAGE_SIZE);
		int numOfPages = sizeOfPages / PAGE_SIZE;
		if (sizeOfPages > size_page_allocator) {
			return NULL;
		}
		uint32 page_adr = page_start_range;
		int free_page_count = 0;
		uint32 first_free_page = 0;
		uint32 first_free_idx = 0;
		uint16 pages_left = 0;
		while (page_adr < page_end_range) {
			uint32 page_idx = (page_adr - page_start_range)/PAGE_SIZE;
			uint16 page_perm = page_perms[page_idx];
			if(page_perm > 0) {
		    	 free_page_count = 0;
		    	 first_free_idx = 0;
		    	 page_adr += (PAGE_SIZE * (page_perm));
		    } else {
		    	if (free_page_count == 0) {
		    		first_free_page = page_adr;
		    		first_free_idx = page_idx;
		    	}
		    	free_page_count++;
		    	if (free_page_count == numOfPages) {
		    		break;
		        }
		    page_adr += PAGE_SIZE;
	}
}
	if (free_page_count != numOfPages) {
		return NULL;
	}
	void* virtual_address = (void*)ROUNDDOWN(first_free_page, PAGE_SIZE);
	page_perms[first_free_idx] = numOfPages;
	sys_allocate_user_mem((uint32)virtual_address , sizeOfPages);
	return (void*)virtual_address;
	}
	return NULL;
}
//=================================
// [3] FREE SPACE FROM USER HEAP:
//=================================
void free(void* virtual_address)
{
	//TODO: [PROJECT'24.MS2 - #14] [3] USER HEAP [USER SIDE] - free()
	// Write your code here, remove the panic and write your code
	//panic("free() is not implemented yet...!!");
	 uint32 page_start_range = (uint32)((uint32) myEnv->uheap_limit + PAGE_SIZE);
		uint32 page_end_range = USER_HEAP_MAX;
		uint32 size_page_allocator = page_end_range - page_start_range;
		if((uint32)virtual_address < (uint32)myEnv->uheap_limit &&(uint32)virtual_address >=USER_HEAP_START){
		free_block(virtual_address);
	}else if((uint32)virtual_address >= page_start_range&&(uint32)virtual_address< page_end_range){
		uint32 index_page =  ((uint32)virtual_address  - page_start_range)/PAGE_SIZE;
		uint32 num_of_pages = page_perms[index_page];
		uint32 size = num_of_pages*PAGE_SIZE;
		page_perms[index_page] = 0;
		sys_free_user_mem((uint32)virtual_address,size);
	}else{
		panic("Invalid address");
	}

}
//=================================
// [4] ALLOCATE SHARED VARIABLE:
//=================================
void* smalloc(char *sharedVarName, uint32 size, uint8 isWritable)
{
    //==============================================================
        //DON'T CHANGE THIS CODE========================================
        if (size == 0) return NULL ;
        //==============================================================
        //TODO: [PROJECT'24.MS2 - #18] [4] SHARED MEMORY [USER SIDE] - smalloc()
        // Write your code here, remove the panic and write your code
        //panic("smalloc() is not implemented yet...!!");
        size = ROUNDUP(size,PAGE_SIZE);
        void* va = malloc(size);
        if(va == NULL){
            return NULL;
        }
        int x = sys_createSharedObject(sharedVarName,size,isWritable,va);
        if(x == (int)E_SHARED_MEM_EXISTS){
            return NULL;
        }
        return va;
}

//========================================
// [5] SHARE ON ALLOCATED SHARED VARIABLE:
//========================================
void* sget(int32 ownerEnvID, char *sharedVarName)
{
    //TODO: [PROJECT'24.MS2 - #20] [4] SHARED MEMORY [USER SIDE] - sget()
    // Write your code here, remove the panic and write your code
    //panic("sget() is not implemented yet...!!");
    uint32 size = sys_getSizeOfSharedObject(ownerEnvID,sharedVarName);
    if(size == 0 || size == E_SHARED_MEM_NOT_EXISTS){
        return NULL;
    }
    size = ROUNDUP(size,PAGE_SIZE);
    void* va = malloc(size);
    if(va == NULL){
        return NULL;
    }
    int x = sys_getSharedObject(ownerEnvID,sharedVarName,va);
    if(x == E_SHARED_MEM_NOT_EXISTS){
        return NULL;
    }
    return va;
}


//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//

//=================================
// FREE SHARED VARIABLE:
//=================================
//	This function frees the shared variable at the given virtual_address
//	To do this, we need to switch to the kernel, free the pages AND "EMPTY" PAGE TABLES
//	from main memory then switch back to the user again.
//
//	use sys_freeSharedObject(...); which switches to the kernel mode,
//	calls freeSharedObject(...) in "shared_memory_manager.c", then switch back to the user mode here
//	the freeSharedObject() function is empty, make sure to implement it.

void sfree(void* virtual_address)
{
    //TODO: [PROJECT'24.MS2 - BONUS#4] [4] SHARED MEMORY [USER SIDE] - sfree()
    // Write your code here, remove the panic and write your code
    //panic("sfree() is not implemented yet...!!");
    int32 masked_va = (uint32) virtual_address & 0x7FFFFFFF;
    int x = sys_freeSharedObject(masked_va, virtual_address);
}

//=================================
// REALLOC USER SPACE:
//=================================
//	Attempts to resize the allocated space at "virtual_address" to "new_size" bytes,
//	possibly moving it in the heap.
//	If successful, returns the new virtual_address, in which case the old virtual_address must no longer be accessed.
//	On failure, returns a null pointer, and the old virtual_address remains valid.

//	A call with virtual_address = null is equivalent to malloc().
//	A call with new_size = zero is equivalent to free().

//  Hint: you may need to use the sys_move_user_mem(...)
//		which switches to the kernel mode, calls move_user_mem(...)
//		in "kern/mem/chunk_operations.c", then switch back to the user mode here
//	the move_user_mem() function is empty, make sure to implement it.
void *realloc(void *virtual_address, uint32 new_size)
{
	//[PROJECT]
	// Write your code here, remove the panic and write your code
	panic("realloc() is not implemented yet...!!");
	return NULL;

}


//==================================================================================//
//========================== MODIFICATION FUNCTIONS ================================//
//==================================================================================//

void expand(uint32 newSize)
{
	panic("Not Implemented");

}
void shrink(uint32 newSize)
{
	panic("Not Implemented");

}
void freeHeap(void* virtual_address)
{
	panic("Not Implemented");

}
