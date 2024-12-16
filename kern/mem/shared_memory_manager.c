#include <inc/memlayout.h>
#include "shared_memory_manager.h"
#include"inc/uheap.h"
#include <inc/mmu.h>
#include <inc/error.h>
#include <inc/string.h>
#include <inc/assert.h>
#include <inc/queue.h>
#include <inc/environment_definitions.h>
#include "kern/disk/pagefile_manager.h"
#include <kern/proc/user_environment.h>
#include <kern/trap/syscall.h>
#include "kheap.h"
#include "memory_manager.h"
struct PageElement
{
	uint32* PgVa;
	int32 ownerID ;
	LIST_ENTRY(PageElement) prev_next_info;	/* linked list links */
};// __attribute__((packed))

LIST_HEAD(PageList, PageElement);
struct PageList adrPagesList ;
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
struct Share* get_share(int32 ownerID, char* name);

//===========================
// [1] INITIALIZE SHARES:
//===========================
//Initialize the list and the corresponding lock
void sharing_init()
{
#if USE_KHEAP
	LIST_INIT(&AllShares.shares_list) ;
	init_spinlock(&AllShares.shareslock, "shares lock");
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}

//==============================
// [2] Get Size of Share Object:
//==============================
int getSizeOfSharedObject(int32 ownerID, char* shareName)
{
	//[PROJECT'24.MS2] DONE
	// This function should return the size of the given shared object
	// RETURN:
	//	a) If found, return size of shared object
	//	b) Else, return E_SHARED_MEM_NOT_EXISTS
	//
	struct Share* ptr_share = get_share(ownerID, shareName);
	if (ptr_share == NULL)
		return E_SHARED_MEM_NOT_EXISTS;
	else
		return ptr_share->size;

	return 0;
}

//===========================================================


//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//
//===========================
// [1] Create frames_storage:
//===========================
// Create the frames_storage and initialize it by 0
inline struct FrameInfo** create_frames_storage(int numOfFrames)
{
    //TODO: [PROJECT'24.MS2 - #16] [4] SHARED MEMORY - create_frames_storage()
    //COMMENT THE FOLLOWING LINE BEFORE START CODING
    //panic("create_frames_storage is not implemented yet");
    //Your Code is Here...
    struct FrameInfo** frames_storage = kmalloc(sizeof(struct FrameInfo*) * numOfFrames);
    for (int i = 0; i < numOfFrames; i++) {
        frames_storage[i] = 0;
    }
    return frames_storage;
}

//=====================================
// [2] Alloc & Initialize Share Object:
//=====================================
//Allocates a new shared object and initialize its member
//It dynamically creates the "framesStorage"
//Return: allocatedObject (pointer to struct Share) passed by reference
struct Share* create_share(int32 ownerID, char* shareName, uint32 size, uint8 isWritable)
{
		//TODO: [PROJECT'24.MS2 - #16] [4] SHARED MEMORY - create_share()
	    //COMMENT THE FOLLOWING LINE BEFORE START CODING
	    //panic("create_share is not implemented yet");
	    //Your Code is Here...
	    struct Share* share_ptr = kmalloc(sizeof(struct Share));
	    if(share_ptr == NULL){
	    	return NULL;
	    }
	    uint32 masked_va = (uint32) share_ptr & 0x7FFFFFFF;
	    share_ptr->ID = masked_va;
	    share_ptr->isWritable = isWritable;
	    uint32 sizeOfPages = ROUNDUP(size, PAGE_SIZE);
	    int numOfFrames = sizeOfPages / PAGE_SIZE;
	    struct FrameInfo** frames = create_frames_storage(numOfFrames);
	    share_ptr->framesStorage = frames;
	    strcpy(share_ptr->name, shareName);
	    share_ptr->ownerID = ownerID;
	    share_ptr->references = 1;
	    share_ptr->size = size;
	    return share_ptr;
}

//=============================
// [3] Search for Share Object:
//=============================
//Search for the given shared object in the "shares_list"
//Return:
//	a) if found: ptr to Share object
//	b) else: NULL
struct Share* get_share(int32 ownerID, char* name)
{
    //TODO: [PROJECT'24.MS2 - #17] [4] SHARED MEMORY - get_share()
    //COMMENT THE FOLLOWING LINE BEFORE START CODING
    //panic("get_share is not implemented yet");
    //Your Code is Here...
    acquire_spinlock(&AllShares.shareslock);
    struct Share* share;
    LIST_FOREACH (share, &(AllShares.shares_list)){
        if (share->ownerID == ownerID && strcmp(share->name, name) == 0){
            release_spinlock(&AllShares.shareslock);
            return share;
        }
    }
    release_spinlock(&AllShares.shareslock);
    return NULL;
}

//=========================
// [4] Create Share Object:
//=========================
int createSharedObject(int32 ownerID, char* shareName, uint32 size, uint8 isWritable, void* virtual_address)
{
    //TODO: [PROJECT'24.MS2 - #19] [4] SHARED MEMORY [KERNEL SIDE] - createSharedObject()
    //COMMENT THE FOLLOWING LINE BEFORE START CODING
    //panic("createSharedObject is not implemented yet");
    //Your Code is Here...
    struct Env* myenv = get_cpu_proc(); //The calling environment
    if(myenv->env_id != ownerID){
        return (int)E_NO_SHARE;
    }
    struct Share* share_ptr = get_share(ownerID, shareName);
    if(share_ptr != NULL){
        return E_SHARED_MEM_EXISTS;
    }
    struct Share* share = create_share(ownerID,shareName,size,isWritable);
    acquire_spinlock(&AllShares.shareslock);
    LIST_INSERT_TAIL(&AllShares.shares_list, share);
    release_spinlock(&AllShares.shareslock);
    void* frame_start = kmalloc(size);
    int numOfFrames = size / PAGE_SIZE;
    int32 masked_va = (uint32) virtual_address & 0x7FFFFFFF;
    share->ID = masked_va;
    for(int i = 0; i < numOfFrames; i++){
        uint32* ptr_page_table = NULL;
        get_page_table(ptr_page_directory,(uint32)frame_start,&ptr_page_table);
        struct FrameInfo* fi = get_frame_info(ptr_page_directory,(uint32)frame_start,&ptr_page_table);
        map_frame(myenv->env_page_directory, fi, (uint32)virtual_address,PERM_AVAILABLE|PERM_WRITEABLE|PERM_USER);
        //unmap_frame(ptr_page_directory, (uint32)frame_start);
        share->framesStorage[i] = fi;
        frame_start += PAGE_SIZE;
        virtual_address += PAGE_SIZE;
    }
    return share->ID;
}


//======================
// [5] Get Share Object:
//======================
int getSharedObject(int32 ownerID, char* shareName, void* virtual_address)
{
    //TODO: [PROJECT'24.MS2 - #21] [4] SHARED MEMORY [KERNEL SIDE] - getSharedObject()
    //COMMENT THE FOLLOWING LINE BEFORE START CODING
    //panic("getSharedObject is not implemented yet");
    //Your Code is Here...

    struct Env* myenv = get_cpu_proc(); //The calling environment
    struct Share* share = get_share(ownerID,shareName);
    if(share == NULL){
    	return (int)E_SHARED_MEM_NOT_EXISTS;
    }
    int size = ROUNDUP(share->size,PAGE_SIZE);
    int numOfFrames = size / PAGE_SIZE;
    for(int i =0; i < numOfFrames; i++){
        if(share->isWritable == 1){
            map_frame(myenv->env_page_directory, share->framesStorage[i], (uint32)virtual_address,PERM_AVAILABLE|PERM_WRITEABLE|PERM_USER);
        }else{
            map_frame(myenv->env_page_directory, share->framesStorage[i], (uint32)virtual_address,PERM_AVAILABLE|PERM_USER);
        }
        virtual_address += PAGE_SIZE;
    }
    share->references++;
    return share->ID;
}

//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//

//==========================
// [B1] Delete Share Object:
//==========================
//delete the given shared object from the "shares_list"
//it should free its framesStorage and the share object itself
void free_share(struct Share* ptrShare)
{
    //TODO: [PROJECT'24.MS2 - BONUS#4] [4] SHARED MEMORY [KERNEL SIDE] - free_share()
    //COMMENT THE FOLLOWING LINE BEFORE START CODING
    //panic("free_share is not implemented yet");
    //Your Code is Here...
    acquire_spinlock(&AllShares.shareslock);
    LIST_REMOVE(&AllShares.shares_list, ptrShare);
    release_spinlock(&AllShares.shareslock);
    uint32* pt;
    struct Env* myenv = get_cpu_proc();
    kfree(ptrShare->framesStorage);
    kfree(ptrShare);
}
//========================
// [B2] Free Share Object:
//========================
int freeSharedObject(int32 sharedObjectID, void *startVA)
{
    //TODO: [PROJECT'24.MS2 - BONUS#4] [4] SHARED MEMORY [KERNEL SIDE] - freeSharedObject()
    //COMMENT THE FOLLOWING LINE BEFORE START CODING
    //panic("freeSharedObject is not implemented yet");
    //Your Code is Here...
    struct Share* share;
    struct Share* it_share;
    bool exist = 0;
    acquire_spinlock(&AllShares.shareslock);
    LIST_FOREACH(share, &AllShares.shares_list){
        if(share->ID == sharedObjectID){
        	exist =1;
            break;
        }
    }
    release_spinlock(&AllShares.shareslock);
    struct Env* myenv = get_cpu_proc();
    int size = ROUNDUP(share->size,PAGE_SIZE);
    int numOfFrames = size / PAGE_SIZE;
    void* va = startVA;
    uint32* pt = 0;
    int x =0 ;
    acquire_spinlock(&AllShares.shareslock);
        LIST_FOREACH(it_share, &AllShares.shares_list){
            if(it_share->ownerID == myenv->env_id){
            	x++;
            }
        }
    release_spinlock(&AllShares.shareslock);
    for(int i =0; i < numOfFrames; i++){
    	get_page_table(myenv->env_page_directory,(uint32)va,&pt);
    	unmap_frame(myenv->env_page_directory, (uint32)va);
        if((share->references == 2) || (x == 1)){
            	pd_clear_page_dir_entry(myenv->env_page_directory,(uint32) va);
            	kfree(pt);
            	}

        va += PAGE_SIZE;
    }
    share->references--;
    if(share->references == 0){
    	kfree((void*)share->framesStorage[0]->VA);
        free_share(share);
    }
    tlbflush();
    return 0;
}
