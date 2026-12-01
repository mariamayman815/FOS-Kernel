#include "kheap.h"

#include <inc/memlayout.h>
#include <inc/dynamic_allocator.h>
#include <kern/conc/sleeplock.h>
#include <kern/proc/user_environment.h>
#include <kern/mem/memory_manager.h>
#include "../conc/kspinlock.h"
#include "../conc/ksemaphore.h"
#include <kern/cpu/cpu.h>

/************************************************************************************/
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
//TODO: [PROJECT'26.GM#2] KERNEL HEAP - [0] GIVEN FUNCTIONS
//==============================================
// [1] INITIALIZE KERNEL HEAP:
//==============================================
struct kspinlock kheapLock;
struct kspinlock dynamicLock;
struct PagesData
{
	int PageIndexStart;
	int NumOfPags;
	LIST_ENTRY(PagesData) prev_next_info;
} __attribute__((packed));
LIST_HEAD(PagesList, PagesData);
struct PagesList freePagesList;
int NOfPages[NUM_OF_KHEAP_PAGES];
struct PagesData PagesPool[NUM_OF_KHEAP_PAGES];
struct PagesList availablePagesList;
bool IsBSP[NUM_OF_KHEAP_PAGES];
void kheap_init()
{
	//==================================================================================
	//DON'T CHANGE THESE LINES==========================================================
	//==================================================================================
	{
		buddy_init();
		set_kheap_strategy(KHP_PLACE_CUSTOMFIT);
		kheapPageAllocStart = KERNEL_HEAP_START;
		kheapPageAllocBreak = KERNEL_HEAP_START;
	}
	//==================================================================================
	//==================================================================================
	init_kspinlock(&kheapLock, "kheap_lock");
	init_kspinlock(&dynamicLock, "dynamic_lock");
	memset(NOfPages,0,sizeof(NOfPages));
	memset(IsBSP,0,sizeof(IsBSP));
	LIST_INIT(&(freePagesList));
	LIST_INIT(&availablePagesList);
	for (int i = 0; i < NUM_OF_KHEAP_PAGES; i++)
	{
		LIST_INSERT_HEAD(&availablePagesList, &PagesPool[i]);
	}
}
/************************************************************************************/

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//
/**************************************************/
/* BLOCK ALLOCATOR */
/**************************************************/
void* create_buddy_space()
{
    //TODO: [PROJECT'26.GM#2] KERNEL HEAP - [4] create_buddy_space
    //Your code is here
    //Comment the following line

    void *va = kmalloc(PAGE_SIZE);

    if (va == NULL)
    {
        return NULL;
    }

    int PageNum=((uint32)va-kheapPageAllocStart)/PAGE_SIZE;
    IsBSP[PageNum]=1;
    return va ;


}

void  delete_buddy_space(void *va)
{
    //TODO: [PROJECT'26.GM#2] KERNEL HEAP - [5] delete_buddy_space
    //Your code is here
    //Comment the following line
    if (va == NULL)
    {
        return;
    }
    int PageNum=((uint32)va-kheapPageAllocStart)/PAGE_SIZE;
    IsBSP[PageNum]=0;
    kfree(va);


}

/**************************************************/
/* PAGE ALLOCATOR */
/**************************************************/
void* kmalloc(unsigned int size)
{
	//TODO: [PROJECT'26.GM#2] KERNEL HEAP - [6] kmalloc
	//Your code is here
	acquire_kspinlock(&kheapLock);
	if(size<= DYN_ALLOC_MAX_BLOCK_SIZE){
		release_kspinlock(&kheapLock);
		acquire_kspinlock(&dynamicLock);
		void*va= alloc_block(size);
		release_kspinlock(&dynamicLock);
		return va;
	}

	int adad_elsafahat=ROUNDUP(size,PAGE_SIZE)/PAGE_SIZE;
	int el_tariqa=-1;//0->exact   1->worst

	struct PagesData *cur=LIST_FIRST(&freePagesList);
	struct PagesData *EL_Fit=NULL;

	//exact-worst-break
	for(;cur!=NULL;cur=LIST_NEXT(cur)){
		if(cur->NumOfPags==adad_elsafahat){
			EL_Fit=cur;
			el_tariqa=0;
			break;
		}
		if(cur->NumOfPags>adad_elsafahat&&
				(EL_Fit==NULL||cur->NumOfPags>EL_Fit->NumOfPags))
		{
			EL_Fit=cur;
			el_tariqa=1;
		}
	}


	int el_bedaia;

	if(EL_Fit==NULL){
		int i_gaded=(kheapPageAllocBreak-KERNEL_HEAP_START)/PAGE_SIZE;
		struct PagesData *el_akher= LIST_LAST(&freePagesList);
		int el_zyada=-1;
		bool mariam=0;
		if(el_akher!=NULL && el_akher->PageIndexStart + el_akher->NumOfPags == i_gaded){
			el_zyada=adad_elsafahat-el_akher->NumOfPags;
			el_bedaia=el_akher->PageIndexStart;
			mariam=1;
		}else{
			el_zyada=adad_elsafahat;
			el_bedaia=i_gaded;
		}

		if(el_zyada*PAGE_SIZE>KERNEL_HEAP_MAX-kheapPageAllocBreak){
			release_kspinlock(&kheapLock);
			return NULL;
		}
		kheapPageAllocBreak+=el_zyada*PAGE_SIZE;
		if (mariam)
		{
		    LIST_REMOVE(&freePagesList, el_akher);
		    LIST_INSERT_HEAD(&availablePagesList, el_akher);
		}

	}else{
		el_bedaia=EL_Fit->PageIndexStart;
		if (el_tariqa == 0)
		{
		    LIST_REMOVE(&freePagesList, EL_Fit);
		    LIST_INSERT_HEAD(&availablePagesList, EL_Fit);
		}else if(el_tariqa==1){
			EL_Fit->PageIndexStart=EL_Fit->PageIndexStart+adad_elsafahat;
			EL_Fit->NumOfPags=EL_Fit->NumOfPags-adad_elsafahat;
		}
	}


	uint32 enwan_wahmy=KERNEL_HEAP_START+el_bedaia*PAGE_SIZE;
	for(int mr=0;mr<adad_elsafahat;mr++){
		struct FrameInfo *eltakhzen_inRam;
		allocate_frame(&eltakhzen_inRam);
		map_frame(ptr_page_directory,eltakhzen_inRam,enwan_wahmy+mr*PAGE_SIZE,PERM_WRITEABLE);
	}

	NOfPages[el_bedaia]=adad_elsafahat;
	IsBSP[el_bedaia]=0;
	release_kspinlock(&kheapLock);
	return (void*)enwan_wahmy;
	//Comment the following line
//	kpanic_into_prompt("kmalloc() is not implemented yet...!!");
	/*EFFICIENT IMPLEMENTATION ~O(#FREE BLOCKS + #ALLOCATED PAGES) IS REQUIRED */

}

void kfree(void* virtual_address)
{
	//TODO: [PROJECT'26.GM#2] KERNEL HEAP - [7] kfree
	//Your code is here
	//Comment the following line
	//panic("kfree() not implemented");
	/*EFFICIENT IMPLEMENTATION ~O(#FREE BLOCKS + #FREED PAGES) IS REQUIRED */
	acquire_kspinlock(&kheapLock);
	unsigned int va= (unsigned int)virtual_address;
	if(virtual_address==NULL||va>=kheapPageAllocBreak||va<kheapPageAllocStart){
		release_kspinlock(&kheapLock);
		panic("kfree: invalid virtual address");
	}
	int PageNumber=(va-kheapPageAllocStart)/PAGE_SIZE;
	if(IsBSP[PageNumber]){
		release_kspinlock(&kheapLock);
		acquire_kspinlock(&dynamicLock);
		free_block(virtual_address);
		release_kspinlock(&dynamicLock);
		return;
	}

	if((PageNumber*PAGE_SIZE+kheapPageAllocStart)!=va){
		release_kspinlock(&kheapLock);
		panic("kfree: invalid virtual address");
	}
	int n=NOfPages[PageNumber];
	if(!n) {
		release_kspinlock(&kheapLock);
		panic("kfree: invalid virtual address");
	}
	for(int i=PageNumber;i<PageNumber+n;i++){
		NOfPages[i]=0;
		unmap_frame(ptr_page_directory,kheapPageAllocStart+i*PAGE_SIZE);
	}
	struct PagesData *fPageD = LIST_FIRST(&availablePagesList);
	LIST_REMOVE(&availablePagesList, fPageD);
	fPageD->NumOfPags = n;
	fPageD->PageIndexStart = PageNumber;
	struct PagesData *cur=LIST_FIRST(&freePagesList);
	struct PagesData *nxt=NULL;
	for(;cur!=NULL;cur=nxt){
		if((cur->PageIndexStart+cur->NumOfPags)==fPageD->PageIndexStart){
			fPageD->PageIndexStart=cur->PageIndexStart;
			fPageD->NumOfPags+=cur->NumOfPags;
			nxt=LIST_NEXT(cur);
			LIST_REMOVE(&freePagesList,cur);
			LIST_INSERT_HEAD(&availablePagesList, cur);
			continue;
		}
		else if((fPageD->PageIndexStart+fPageD->NumOfPags)==cur->PageIndexStart){
			fPageD->NumOfPags+=cur->NumOfPags;
			int cnt=(fPageD->NumOfPags+fPageD->PageIndexStart)*PAGE_SIZE;
			if(cnt+kheapPageAllocStart!=kheapPageAllocBreak)
				LIST_INSERT_BEFORE(&freePagesList,cur,fPageD);
			else{
				kheapPageAllocBreak=kheapPageAllocStart+fPageD->PageIndexStart*PAGE_SIZE;
				 LIST_INSERT_HEAD(&availablePagesList, fPageD);
			}
			LIST_REMOVE(&freePagesList,cur);
			LIST_INSERT_HEAD(&availablePagesList, cur);
			release_kspinlock(&kheapLock);
			return;
		}
		else if((fPageD->PageIndexStart+fPageD->NumOfPags)<cur->PageIndexStart){
			int cnt=(fPageD->NumOfPags+fPageD->PageIndexStart)*PAGE_SIZE;
			if(cnt+kheapPageAllocStart!=kheapPageAllocBreak)
				LIST_INSERT_BEFORE(&freePagesList,cur,fPageD);
			else{
				kheapPageAllocBreak=kheapPageAllocStart+fPageD->PageIndexStart*PAGE_SIZE;
				 LIST_INSERT_HEAD(&availablePagesList, fPageD);
			}
			release_kspinlock(&kheapLock);
			return;
		}
		nxt=LIST_NEXT(cur);
	}
	int cnt=(fPageD->NumOfPags+fPageD->PageIndexStart)*PAGE_SIZE;
	if(cnt+kheapPageAllocStart!=kheapPageAllocBreak)
		LIST_INSERT_TAIL(&freePagesList,fPageD);
	else{
		kheapPageAllocBreak=kheapPageAllocStart+fPageD->PageIndexStart*PAGE_SIZE;
		 LIST_INSERT_HEAD(&availablePagesList, fPageD);
	}

	release_kspinlock(&kheapLock);
}
unsigned int kheap_physical_address(unsigned int virtual_address)
{
	//TODO: [PROJECT'26.GM#2] KERNEL HEAP - [8] kheap_physical_address
	//Your code is here
	//Comment the following line
//	panic("kheap_physical_address() is not implemented yet...!!");
	uint32 *ptr_page_table = NULL;

	struct FrameInfo *frameInfo =get_frame_info(ptr_page_directory, virtual_address, &ptr_page_table);

	if (frameInfo == NULL)
	    return 0;

	return to_physical_address(frameInfo) + PGOFF(virtual_address);
	/*EFFICIENT IMPLEMENTATION ~O(1) IS REQUIRED */
}

unsigned int kheap_virtual_address(unsigned int physical_address)
{
	//TODO: [PROJECT'26.GM#2] KERNEL HEAP - [9] kheap_virtual_address
	//Your code is here
	//Comment the following line
//	panic("kheap_virtual_address() is not implemented yet...!!");

	if (PPN(physical_address) >= number_of_frames)
	        return 0;

	    struct FrameInfo *frame = to_frame_info(physical_address);

	    if (frame == NULL || frame->VAddress == 0)
	        return 0;

	    return frame->VAddress + PGOFF(physical_address);



	/*EFFICIENT IMPLEMENTATION ~O(1) IS REQUIRED */
}

//=================================================================================//
//============================== BONUS FUNCTION ===================================//
//=================================================================================//
// krealloc():

//	Attempts to resize the allocated space at "virtual_address" to "new_size" bytes,
//	possibly moving it in the heap.
//	If successful, returns the new virtual_address, in which case the old virtual_address must no longer be accessed.
//	On failure, returns a null pointer, and the old virtual_address remains valid.

//	A call with virtual_address = null is equivalent to kmalloc().
//	A call with new_size = zero is equivalent to kfree().
void *krealloc(void *virtual_address, uint32 new_size)
{
	//TODO: [PROJECT'26.BONUS#1] KERNEL REALLOC - krealloc
	//Your code is here
	//Comment the following line
//	panic("krealloc() is not implemented yet...!!");
	// like kmalloc
		if (virtual_address == NULL)
			return kmalloc(new_size);

		// like kfree
		if (new_size == 0)
		{
			kfree(virtual_address);
			return NULL;
		}

		uint32 va = (uint32)virtual_address;
		uint32 oldSize;        // usable bytes of the old allocation
		uint32 oldPages = 0;
		bool isBlock;

		// read the allocation info under the lock, then release it
		// (kmalloc/kfree take the same lock, so we must not hold it when calling them)
		acquire_kspinlock(&kheapLock);
		if (va < kheapPageAllocStart || va >= kheapPageAllocBreak)
		{
			release_kspinlock(&kheapLock);
			panic("krealloc: invalid virtual address");
		}
		uint32 idx = (va - kheapPageAllocStart) / PAGE_SIZE;
		isBlock = IsBSP[idx];
		if (isBlock)
		{
			oldSize = get_block_size(virtual_address) - META_DATA_SIZE;
		}
		else
		{
			if (va != kheapPageAllocStart + idx * PAGE_SIZE || NOfPages[idx] == 0)
			{
				release_kspinlock(&kheapLock);
				panic("krealloc: invalid virtual address");
			}
			oldPages = NOfPages[idx];
			oldSize = oldPages * PAGE_SIZE;
		}
		release_kspinlock(&kheapLock);

		// block -> block: the buddy allocator resizes it
		if (isBlock && new_size <= DYN_ALLOC_MAX_BLOCK_SIZE)
			return realloc_block(virtual_address, new_size);

		// page -> page with the same number of pages: nothing to do
		if (!isBlock && new_size > DYN_ALLOC_MAX_BLOCK_SIZE &&
			ROUNDUP(new_size, PAGE_SIZE) / PAGE_SIZE == oldPages)
			return virtual_address;

		// general case also block<->page : allocate, copy, free
		void *newVa = kmalloc(new_size);
		if (newVa == NULL)
			return NULL;// old allocation stays valid

		uint32 copySize = (oldSize < new_size) ? oldSize : new_size;
		memcpy(newVa, virtual_address, copySize);
		kfree(virtual_address);
		return newVa;

}
