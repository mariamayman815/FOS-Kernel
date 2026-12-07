#include <inc/memlayout.h>
#include "shared_memory_manager.h"

#include <inc/mmu.h>
#include <inc/error.h>
#include <inc/string.h>
#include <inc/assert.h>
#include <inc/queue.h>
#include <inc/syscall.h>
#include <inc/environment_definitions.h>
#include <kern/cpu/cpu.h>
#include <kern/proc/user_environment.h>
#include "kheap.h"
#include "memory_manager.h"

void free_share(struct Share* ptrShare);
struct Share* alloc_share(int32 ownerID, char* shareName, uint32 size, uint8 isWritable);

/************************************************************************************/
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
//TODO: [PROJECT'26.IM#6] SHARED MEMORY - [0] GIVEN FUNCTIONS
//===========================
// [1] INITIALIZE SHARES:
//===========================
//Initialize the list and the corresponding lock
void sharing_init()
{
#if USE_KHEAP
	LIST_INIT(&AllShares.shares_list) ;
	init_kspinlock(&AllShares.shareslock, "shares lock");
	//init_sleeplock(&AllShares.sharessleeplock, "shares sleep lock");
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}
//===========================
// [2] Allocate ShareHandle:
//===========================
//Allocate ShareHandle object from the local storage of the given env
//Return:
//	a) if found: new ShareHandle object
//	b) else: NULL
struct ShareHandle* allocate_share_handle(struct Env* e)
{
	struct ShareHandle* handle = LIST_FIRST(&(e->__fshl__));
	if (handle == NULL) return NULL;
	LIST_REMOVE(&(e->__fshl__), handle);
	return handle;
}
//===========================
// [3] Free ShareHandle:
//===========================
//Free ShareHandle object by adding it to the local storage of the given env
void free_share_handle(struct Env* e, struct ShareHandle* shareHandle)
{
	if (shareHandle == NULL) return ;
	memset(shareHandle, 0, sizeof(struct ShareHandle));
	LIST_INSERT_HEAD(&(e->__fshl__), shareHandle);
}
//=========================
// [4] Find Share Object:
//=========================
//Search for the given shared object in the "shareHandles" of the owner env
//Return:
//	a) if found: ID of the shared object
//	b) else: E_SHARED_MEM_NOT_EXISTS
int find_share(int32 ownerID, char* name)
{
#if USE_KHEAP
	struct Env* ownerEnv;
	envid2env(ownerID, &ownerEnv, 0);

	int ret = E_SHARED_MEM_NOT_EXISTS;
	struct ShareHandle* shrHandle = NULL;
	acquire_kspinlock(&(ownerEnv->shareHandles.handleslock));
	{
		LIST_FOREACH(shrHandle, &(ownerEnv->shareHandles.share_handles_list), ShareHandle)
		{
			//cprintf("shared var name = %s compared with %s\n", name, shr->name);
			if(strcmp(name, shrHandle->name)==0)
			{
				//cprintf("%s found\n", name);
				ret = shrHandle->ID;
				break;
			}
		}
	}
	release_kspinlock(&(ownerEnv->shareHandles.handleslock));
	return ret;
#else
	panic("not handled when KERN HEAP is disabled");
#endif
}
/************************************************************************************/


//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//=====================================
// [1] Alloc & Initialize Share Object:
//=====================================
//Allocates a new shared object and initialize its member
//It dynamically creates the "framesStorage"
//Return: allocatedObject (pointer to struct Share) passed by reference
struct Share* alloc_share(int32 ownerID, char* shareName, uint32 size, uint8 isWritable)
{
	//bet3mel share object gedid
	// elly bynadi elfanction dy el owner
	//TODO: [PROJECT'26.IM#6] SHARED MEMORY - [1] alloc_share
	//Your code is here
	//Comment the following line
	//panic("alloc_share() is not implemented yet...!!");
	if(size==0) return NULL;
	// ben allocat from kheap best5dam kmalloc
	struct Share* shareObjectAllocated =kmalloc(sizeof(struct Share));
	//check kmalloc lwo 3amalet return b null
	if(shareObjectAllocated==NULL) return NULL;
	// ben7ot kol freme et7agaz ll share object fi struct beta3h
	// bengeeb 3adad el frames we ne7giz be kmalloc
	uint32 sizeFrameInfo= (ROUNDUP(size, PAGE_SIZE) / PAGE_SIZE)*sizeof(struct FrameInfo*);
	struct FrameInfo** framesStorageKH=kmalloc(sizeFrameInfo);
	// check lwo kmalloc 3amalet return b null
	if(framesStorageKH==NULL) {
		// delete share object 3ashan mafeesh makan n7ot feh el frames
		kfree(shareObjectAllocated);
		return NULL;
	}
	// ne7ot kol el data
	memset(framesStorageKH, 0, sizeFrameInfo);
	shareObjectAllocated->ownerID=ownerID;
	//handel this case
	strncpy(shareObjectAllocated->name, shareName, NAMELEN - 1);
	shareObjectAllocated->name[NAMELEN - 1] = '\0';
	shareObjectAllocated->size=size;
	shareObjectAllocated->isWritable=isWritable;
	shareObjectAllocated->references=1;
	shareObjectAllocated->framesStorage=framesStorageKH;
	shareObjectAllocated->ID = (int32)((uint32)shareObjectAllocated & (uint32)0x7FFFFFFF);
	shareObjectAllocated->handle = NULL; // el 2dli de hatt7at fi create_shared_object
	return shareObjectAllocated;
}


//=========================
// [2] Create Share Object:
//=========================
int create_shared_object(int32 ownerID, char* shareName, uint32 size, uint8 isWritable, void* virtual_address)
{
	//TODO: [PROJECT'26.IM#6] SHARED MEMORY - [4] create_shared_object
	//Your code is here
	//Comment the following line
	//panic("create_shared_object() is not implemented yet...!!");
	//cprintf("create_shared_object: name=%s size=%u va=%x\n", shareName, size, virtual_address);
	//check if already exists
	if(find_share(ownerID, shareName)!=E_SHARED_MEM_NOT_EXISTS)
		return E_SHARED_MEM_EXISTS;
	// alloc share object
	struct Share* shareObjectKH= alloc_share( ownerID,  shareName,  size,  isWritable);
	if(shareObjectKH==NULL){
		return E_NO_SHARE;
	}
	// get env
	struct Env* myenv = get_cpu_proc(); //The calling environment
	struct ShareHandle* handleShare = allocate_share_handle(myenv);
	// low mafish handel delete all spaces allocated
	if(handleShare==NULL){
		kfree(shareObjectKH->framesStorage);
		kfree(shareObjectKH);
		return E_NO_SHARE_HANDLE;
	}
	handleShare->ID=shareObjectKH->ID;
	// handel shareName
	strncpy(handleShare->name, shareName, NAMELEN - 1);
	handleShare->name[NAMELEN - 1] = '\0';
	shareObjectKH->handle=handleShare;

	int numOfPages=ROUNDUP(size, PAGE_SIZE) / PAGE_SIZE;
	//handel RAAAAAAM
	// low mafesh frames tkafi el frames elMatloba-> delete all spaces allocated
	for(int i=0;i<numOfPages;i++){
		struct FrameInfo* ptr_frame_info = NULL;
		allocate_frame(&ptr_frame_info);
		if(ptr_frame_info==NULL){
			for(int j=0;j<i;j++){
				unmap_frame(myenv->env_page_directory,(uint32)virtual_address + j * PAGE_SIZE);
			}
			free_share_handle(myenv,handleShare);
			kfree(shareObjectKH->framesStorage);
			kfree(shareObjectKH);
			return E_NO_SHARE;
		}
		map_frame(myenv->env_page_directory, ptr_frame_info, (uint32)virtual_address + i * PAGE_SIZE, PERM_USER | PERM_WRITEABLE);
		shareObjectKH->framesStorage[i] = ptr_frame_info;
	}
	// locks to critical section
	acquire_kspinlock(&(myenv->shareHandles.handleslock));
	LIST_INSERT_HEAD(&(myenv->shareHandles.share_handles_list), handleShare);
	release_kspinlock(&(myenv->shareHandles.handleslock));
	acquire_kspinlock(&(AllShares.shareslock));
	LIST_INSERT_HEAD(&(AllShares.shares_list), shareObjectKH);
	release_kspinlock(&(AllShares.shareslock));
	//cprintf("DONE create_shared_object\n");
	return shareObjectKH->ID;
}
//==============================
// [3] Get Info of Share Object:
//==============================
int get_share_info(int32 ownerID, char* shareName, int *size)
{
	//TODO: [PROJECT'26.IM#6] SHARED MEMORY - [2] get_share_info
	//Your code is here
	//Comment the following line
	//panic("get_share_info() is not implemented yet...!!");
	struct Env* ownerEnv = NULL;
	// bengeeb el owner env we check is not null
	if (envid2env(ownerID, &ownerEnv, 0) != 0 || ownerEnv == NULL)
	{
	    *size = 0;
	    return E_SHARED_MEM_NOT_EXISTS;
	}
	// get share id
	int id=find_share(ownerID,shareName);
	if(id!=E_SHARED_MEM_NOT_EXISTS)
	{
		// return id to ptrshareObject
		struct Share* shareObject= (struct Share*)(id| (uint32)0x80000000);
		*size= shareObject->size;
	}
	else *size=0;
	return id;
}

//======================
// [4] Get Share Object:
//======================
int get_shared_object(int shareID, void* virtual_address)
{
	//TODO: [PROJECT'26.IM#6] SHARED MEMORY - [6] get_shared_object
	//Your code is here
	//Comment the following line
	//panic("get_shared_object() is not implemented yet...!!");
	//now env
	struct Env* myenv = get_cpu_proc(); //The calling environment
	// check if shareID valid
	if(shareID<=0) return E_SHARED_MEM_NOT_EXISTS;
	struct Share* shareObject = (struct Share*)((uint32)shareID | (uint32)0x80000000);
	struct Share* elShareObjectel7aly = NULL;
	bool found = 0;

	acquire_kspinlock(&(AllShares.shareslock));
	LIST_FOREACH(elShareObjectel7aly, &(AllShares.shares_list), Share)
	{
		if (elShareObjectel7aly == shareObject && elShareObjectel7aly->ID == shareID)
		{
			found = 1;
			break;
		}
	}
	if (!found)
	{
		release_kspinlock(&(AllShares.shareslock));
		return E_SHARED_MEM_NOT_EXISTS;
	}
	shareObject->references++;
	release_kspinlock(&(AllShares.shareslock));
	int numOfPages=ROUNDUP(shareObject->size, PAGE_SIZE) / PAGE_SIZE;
	int prem=PERM_USER;
	// map el frames beta3et el share object be el pages beta3et el env
	for(int i=0;i<numOfPages;i++){
		prem=PERM_USER;
		if(shareObject->isWritable)
			prem=prem|PERM_WRITEABLE;
		map_frame(myenv->env_page_directory, shareObject->framesStorage[i], (uint32)virtual_address + i * PAGE_SIZE, prem);
	}

	return 0;

}

//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//
//=========================
// [1] Delete Share Object:
//=========================
//delete the given shared object from the "shares_list"
//it should free its framesStorage and the share object itself
void free_share(struct Share* ptrShare)
{
	//TODO: [PROJECT'26.BONUS#4] EXIT #2 - [4] free_share
	//Your code is here
	//Comment the following line
	panic("free_share() is not implemented yet...!!");

}

//=========================
// [2] Free Share Object:
//=========================
int delete_shared_object(struct Env* e, int shareID, void *startVA)
{
	//TODO: [PROJECT'26.BONUS#4] EXIT #2 - [5] delete_shared_object
	//Your code is here
	//Comment the following line
	panic("delete_shared_object() is not implemented yet...!!");
}
