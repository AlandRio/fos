/*
 * dynamic_allocator.c
 *
 *  Created on: Sep 21, 2023
 *      Author: HP
 */
#include <inc/assert.h>
#include <inc/string.h>
#include "../inc/dynamic_allocator.h"


//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//

//=====================================================
// 1) GET BLOCK SIZE (including size of its meta data):
//=====================================================
__inline__ uint32 get_block_size(void* va)
{
	uint32 *curBlkMetaData = ((uint32 *)va - 1) ;
	return (*curBlkMetaData) & ~(0x1);
}

//===========================
// 2) GET BLOCK STATUS:
//===========================
__inline__ int8 is_free_block(void* va)
{
	uint32 *curBlkMetaData = ((uint32 *)va - 1) ;
	return (~(*curBlkMetaData) & 0x1) ;
}

//===========================
// 3) ALLOCATE BLOCK:
//===========================

void *alloc_block(uint32 size, int ALLOC_STRATEGY)
{
	void *va = NULL;
	switch (ALLOC_STRATEGY)
	{
	case DA_FF:
		va = alloc_block_FF(size);
		break;
	case DA_NF:
		va = alloc_block_NF(size);
		break;
	case DA_BF:
		va = alloc_block_BF(size);
		break;
	case DA_WF:
		va = alloc_block_WF(size);
		break;
	default:
		cprintf("Invalid allocation strategy\n");
		break;
	}
	return va;
}

//===========================
// 4) PRINT BLOCKS LIST:
//===========================

void print_blocks_list(struct MemBlock_LIST list)
{
	cprintf("=========================================\n");
	struct BlockElement* blk ;
	cprintf("\nDynAlloc Blocks List:\n");
	LIST_FOREACH(blk, &list)
	{
		cprintf("(size: %d, isFree: %d)\n", get_block_size(blk), is_free_block(blk)) ;
	}
	cprintf("=========================================\n");

}
//
////********************************************************************************//
////********************************************************************************//

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

bool is_initialized = 0;
//==================================
//==================================
// [1] INITIALIZE DYNAMIC ALLOCATOR:
//==================================
void initialize_dynamic_allocator(uint32 daStart, uint32 initSizeOfAllocatedSpace)
{
	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		if (initSizeOfAllocatedSpace % 2 != 0) initSizeOfAllocatedSpace++; //ensure it's multiple of 2
		if (initSizeOfAllocatedSpace == 0){
			return;
		}
		is_initialized = 1;
	}
	//==================================================================================
	//==================================================================================

	//TODO: [PROJECT'24.MS1 - #04] [3] DYSNAMIC ALLOCATOR - initialize_dynamic_allocator
	//COMMENT THE FOLLOWING LINE BEFORE START CODING
	//panic("initialize_dynamic_allocator is not implemented yet");
	//Your Code is Here...
	uint32 * beginBlock =(uint32*) daStart ;
	*beginBlock = 1 ;
	uint32 * endBlock = (uint32*)(daStart +  initSizeOfAllocatedSpace - sizeof(int) );
	*endBlock = 1 ;
	uint32 * headerBlock =(uint32*) (daStart+sizeof(int)) ;
	*headerBlock = initSizeOfAllocatedSpace - 2*sizeof(int);
	uint32 * footerBlock = (uint32*) (daStart +  initSizeOfAllocatedSpace - 2*sizeof(int)) ;
	*footerBlock = initSizeOfAllocatedSpace - 2*sizeof(int);
	struct BlockElement *firstElem = (struct BlockElement *)(daStart + 2*sizeof(int));
	LIST_INIT(&freeBlocksList);
	LIST_INSERT_HEAD(&freeBlocksList, firstElem);
}
//==================================
// [2] SET BLOCK HEADER & FOOTER:
//==================================
void set_block_data(void* va, uint32 totalSize, bool isAllocated)
{

	//TODO: [PROJECT'24.MS1 - #05] [3] DYNAMIC ALLOCATOR - set_block_data
	//COMMENT THE FOLLOWING LINE BEFORE START CODING
	//panic("set_block_data is not implemented yet");
	//Your Code is Here...
	uint32 *headerMetaData = (uint32*)((uint32*)va - 1) ;
	uint32 *footerMetaData = (uint32*)((char*)va + totalSize -8) ;
	*headerMetaData = (totalSize |isAllocated);
	*footerMetaData= (totalSize |isAllocated);
}
//=========================================
// [3] ALLOCATE BLOCK BY FIRST FIT:
//=========================================
void *alloc_block_FF(uint32 size) {
    if (size % 2 != 0) size++;
    if (size < DYN_ALLOC_MIN_BLOCK_SIZE)
        size = DYN_ALLOC_MIN_BLOCK_SIZE;
    if (!is_initialized) {
        uint32 required_size = size + 2 * sizeof(int) + 2 * sizeof(int);
        uint32 da_start = (uint32)sbrk(ROUNDUP(required_size, PAGE_SIZE) / PAGE_SIZE);
        uint32 da_break = (uint32)sbrk(0);
        initialize_dynamic_allocator(da_start, da_break - da_start);
    }
    struct BlockElement* blk;
    uint32 required_size = size + 2 * sizeof(int);
    LIST_FOREACH(blk, &freeBlocksList) {
        uint32 block_size = get_block_size(blk);
        if (block_size >= required_size) {
            if (block_size - required_size >= 4 * sizeof(int)) {
                struct BlockElement* new_block = (struct BlockElement*)((uint32)blk + required_size);
                set_block_data(blk, required_size, 1);
                set_block_data(new_block, block_size - required_size, 0);
                LIST_INSERT_AFTER(&freeBlocksList, blk , new_block);
            } else {
            	set_block_data(blk, block_size, 1);
            }
			LIST_REMOVE(&freeBlocksList,blk);
            return blk;
        }
    }
    uint32 da_start = (uint32)sbrk(ROUNDUP(required_size, PAGE_SIZE) / PAGE_SIZE);
    uint32 da_break = (uint32)sbrk(0);
    if (da_start != (uint32)-1) {
        uint32 *endBlock = (uint32*)(da_break - 4);
        *endBlock = 1;

        uint32 brk_size = da_break - da_start;

        if (is_free_block((void*)da_start - 4)) {
            struct BlockElement* last = LIST_LAST(&freeBlocksList);

            if ((brk_size + get_block_size(last)) - required_size < 4 * sizeof(int)) {
                set_block_data(last, brk_size + get_block_size(last), 1);
                LIST_REMOVE(&freeBlocksList, last);
            } else {
                struct BlockElement* new_block = (struct BlockElement*)((uint32)last + required_size);
                set_block_data(new_block, (brk_size + get_block_size(last)) - required_size, 0);
                set_block_data(last, required_size, 1);
                LIST_REMOVE(&freeBlocksList, last);
                LIST_INSERT_TAIL(&freeBlocksList, new_block);
            }
            return (void*)last;
        } else {
            if (brk_size - required_size > 4 * sizeof(int)) {
                struct BlockElement* new_block = (struct BlockElement*)((void*)da_start + required_size);
                set_block_data(new_block, brk_size - required_size, 0);
                set_block_data((uint32*)da_start, required_size, 1);
                LIST_INSERT_TAIL(&freeBlocksList, new_block);
            } else {
                set_block_data((uint32*)da_start, brk_size, 1);
            }
            return (void*)da_start;
        }
    }
    return NULL;
}

//=========================================
// [4] ALLOCATE BLOCK BY BEST FIT:
//=========================================
void *alloc_block_BF(uint32 size)
{
	if (size % 2 != 0) size++;
	    if (size < DYN_ALLOC_MIN_BLOCK_SIZE)
	        size = DYN_ALLOC_MIN_BLOCK_SIZE;
	    if (!is_initialized) {
	        uint32 required_size = size + 2 * sizeof(int) + 2 * sizeof(int);
	        uint32 da_start = (uint32)sbrk(ROUNDUP(required_size, PAGE_SIZE) / PAGE_SIZE);
	        uint32 da_break = (uint32)sbrk(0);
	        initialize_dynamic_allocator(da_start, da_break - da_start);
	    }
	    struct BlockElement* blk;
	    struct BlockElement* minBlock;
	    uint32 required_size = size + 2 * sizeof(int);
	    uint32 min = 0;
	    LIST_FOREACH(blk,&freeBlocksList){
	    	uint32 block_size = get_block_size(blk);
	    	if(block_size>min){
	    		min=block_size;
	    	}
	    }
	    LIST_FOREACH(blk, &freeBlocksList) {
	        uint32 block_size = get_block_size(blk);
	        if(block_size >= required_size &&  block_size <= min ){
	        	min = block_size;
	        	minBlock = blk;
	        }
	    }
	    if (min >= required_size) {
	                if (min - required_size >= 4 * sizeof(int)) {
	                    struct BlockElement* new_block = (struct BlockElement*)((uint32)minBlock + required_size);
	                    set_block_data(new_block, min - required_size, 0);
	                    set_block_data(minBlock, required_size, 1);
	                    LIST_INSERT_AFTER(&freeBlocksList, minBlock , new_block);
	                } else {
	                	set_block_data(minBlock, min, 1);
	                }
	    			LIST_REMOVE(&freeBlocksList,minBlock);
	                return minBlock; // Return pointer to the usable part of the block

	            }

	    uint32 da_start = (uint32)sbrk(ROUNDUP(required_size, PAGE_SIZE) / PAGE_SIZE);
	        uint32 da_break = (uint32)sbrk(0);
	        if (da_start != (uint32)-1) {
	            uint32 *endBlock = (uint32*)(da_break - 4);
	            *endBlock = 1;

	            uint32 brk_size = da_break - da_start;

	            if (is_free_block((void*)da_start - 4)) {
	                struct BlockElement* last = LIST_LAST(&freeBlocksList);

	                if ((brk_size + get_block_size(last)) - required_size < 4 * sizeof(int)) {
	                    set_block_data(last, brk_size + get_block_size(last), 1);
	                    LIST_REMOVE(&freeBlocksList, last);
	                } else {
	                    struct BlockElement* new_block = (struct BlockElement*)((uint32)last + required_size);
	                    set_block_data(new_block, (brk_size + get_block_size(last)) - required_size, 0);
	                    set_block_data(last, required_size, 1);
	                    LIST_REMOVE(&freeBlocksList, last);
	                    LIST_INSERT_TAIL(&freeBlocksList, new_block);
	                }
	                return (void*)last;
	            } else {
	                if (brk_size - required_size > 4 * sizeof(int)) {
	                    struct BlockElement* new_block = (struct BlockElement*)((void*)da_start + required_size);
	                    set_block_data(new_block, brk_size - required_size, 0);
	                    set_block_data((uint32*)da_start, required_size, 1);
	                    LIST_INSERT_TAIL(&freeBlocksList, new_block);
	                } else {
	                    set_block_data((uint32*)da_start, brk_size, 1);
	                }
	                return (void*)da_start;
	            }
	        }
	        return NULL;
}
//===================================================
// [5] FREE BLOCK WITH COALESCING:
//===================================================
void free_block(void *va) {
	uint32* cur_block = (uint32*)(va );
    uint32* next_block = (uint32*)((char*)va + get_block_size(cur_block));
    uint32* prev_block = (uint32*)((char*)va - get_block_size(cur_block -  1));
    if(freeBlocksList.size==0){
    	set_block_data(cur_block,get_block_size(cur_block),0);
    	LIST_INSERT_HEAD(&freeBlocksList,(struct BlockElement* )cur_block);
    }else{
    if(is_free_block(next_block)&&is_free_block(prev_block)){
        set_block_data(cur_block,get_block_size(cur_block),0);
    	set_block_data(prev_block,get_block_size(cur_block)+get_block_size(prev_block)+get_block_size(next_block),0);
    	cur_block = prev_block;
    	LIST_REMOVE(&freeBlocksList,(struct BlockElement* )next_block);
;    }else if(!is_free_block(next_block)&&is_free_block(prev_block)){
    set_block_data(cur_block,get_block_size(cur_block),0);
	set_block_data(prev_block,get_block_size(cur_block)+get_block_size(prev_block),0);
}else if(is_free_block(next_block)&&!is_free_block(prev_block)){
    set_block_data(cur_block,get_block_size(cur_block),0);
	set_block_data(cur_block,get_block_size(cur_block)+get_block_size(next_block),0);
	LIST_INSERT_BEFORE(&freeBlocksList,(struct BlockElement* )next_block,(struct BlockElement* )cur_block);
	LIST_REMOVE(&freeBlocksList,(struct BlockElement* )next_block);
}else{
    set_block_data(cur_block, get_block_size(cur_block), 0);
	struct BlockElement * blk ;
	LIST_FOREACH(blk,&freeBlocksList){
		if((uint32 )blk > (uint32)cur_block ){
			if(blk == freeBlocksList.lh_first ){
				LIST_INSERT_HEAD(&freeBlocksList,(struct BlockElement* )cur_block);
				return;
			}
			LIST_INSERT_BEFORE(&freeBlocksList,(struct BlockElement* )blk,(struct BlockElement* )cur_block);
			return;
		}
	}
	LIST_INSERT_TAIL(&freeBlocksList,(struct BlockElement* )cur_block);

}
    }
}

//=========================================
// [6] REALLOCATE BLOCK BY FIRST FIT:
//=========================================
void *realloc_block_FF(void* va, uint32 new_size)
{
	//TODO: [PROJECT'24.MS1 - #08] [3] DYNAMIC ALLOCATOR - realloc_block_FF
	//COMMENT THE FOLLOWING LINE BEFORE START CODING
	//panic("realloc_block_FF is not implemented yet");
	//Your Code is Here...
	if(va==NULL&&new_size>0){
			return alloc_block_FF(new_size);
		}
		else if(va!= NULL&&new_size==0){
			free_block(va);
		}
		else if(va!= NULL&&new_size>0){
			uint32 bSize=get_block_size(va);
		    uint32* next_block = (uint32*)((char*)va + get_block_size((uint32*)va));
			if(bSize<new_size+8){
				if(!is_free_block(next_block)){
					uint32* y = alloc_block_FF(new_size);
					uint32* x= NULL;
					if(y){
						 x=memcpy(y,va,get_block_size(va)-8);
						free_block(va);
					}else{
						return va;
					}
					return x;
				}else{
					if((bSize+get_block_size(next_block))<new_size+8)
											{
											uint32* y = alloc_block_FF(new_size);
											uint32* x= NULL;
											if(y){
												 x=memcpy(y,va,get_block_size(va)-8);
												free_block(va);
											}
											return x;
											}else{
												if((bSize+get_block_size(next_block))-(new_size+8)>=16){
													uint32* new_block = (uint32*)((char*)va + new_size+8);
													set_block_data(new_block,(bSize+get_block_size(next_block))-(new_size+8),0);
													set_block_data(va,new_size+8,1);
													LIST_INSERT_BEFORE(&freeBlocksList,(struct BlockElement*)next_block,(struct BlockElement*)new_block);
													LIST_REMOVE(&freeBlocksList,(struct BlockElement*)next_block);
												}else{
												    set_block_data(va,bSize+get_block_size(next_block),1);
													LIST_REMOVE(&freeBlocksList,(struct BlockElement*)next_block);
												}
						}
						return va ;
				}
			}
			else if(bSize>new_size+8){
				if(is_free_block(next_block)){
					uint32* new_block = (uint32*)((char*)va + new_size+8);
					set_block_data(va,new_size+8,1);
					set_block_data(new_block,(bSize-(new_size+8))+get_block_size(next_block),0);
					LIST_INSERT_BEFORE(&freeBlocksList ,(struct BlockElement*)next_block ,(struct BlockElement*)new_block);
					LIST_REMOVE(&freeBlocksList,(struct BlockElement*)next_block);
				}else{
					if(bSize -(new_size+8) >= 16 ){
						uint32* new_block = (uint32*)((char*)va + new_size+8);
						set_block_data(va,new_size+8,1);
						set_block_data(new_block,bSize -(new_size+8),0);
						struct BlockElement * blk ;
							LIST_FOREACH(blk,&freeBlocksList){
								if((uint32 )blk > (uint32)new_block ){
									if(blk == freeBlocksList.lh_first ){
										LIST_INSERT_HEAD(&freeBlocksList,(struct BlockElement* )new_block);
										return va;
									}
									LIST_INSERT_BEFORE(&freeBlocksList,(struct BlockElement* )blk,(struct BlockElement* )new_block);
									return va;
								}
							}
							LIST_INSERT_TAIL(&freeBlocksList,(struct BlockElement* )new_block);
							return va ;
					}
				}
				return va ;
			}else if(bSize==new_size+8){
				return va;
			}
		}
	return NULL;
}

/*********************************************************************************************/
/*********************************************************************************************/
/*********************************************************************************************/
//=========================================
// [7] ALLOCATE BLOCK BY WORST FIT:
//=========================================
void *alloc_block_WF(uint32 size)
{
	panic("alloc_block_WF is not implemented yet");
	return NULL;
}

//=========================================
// [8] ALLOCATE BLOCK BY NEXT FIT:
//=========================================
void *alloc_block_NF(uint32 size)
{
	panic("alloc_block_NF is not implemented yet");
	return NULL;
}
