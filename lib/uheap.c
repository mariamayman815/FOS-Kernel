#include <inc/lib.h>

/************************************************************************************/
struct allocate_info
{
	uint32 number_of_pages;
	bool isBuddy_System;
};
struct Area {
	uint32 start_Vaddress;
	uint32 pages;
	LIST_ENTRY(Area) prev_next_info;
};
LIST_HEAD(Areas, Area);

struct Areas Free_areas;

struct allocate_info allocated_pages[NUM_OF_UHEAP_PAGES];

struct Area areas_pointers[NUM_OF_UHEAP_PAGES];

//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
//TODO: [PROJECT'26.IM#2] USER HEAP - [0] GIVEN FUNCTION
int __firstTimeFlag = 1;
void uheap_init()
{
	if(__firstTimeFlag)
	{
		buddy_init();
		LIST_INIT(&Free_areas);
		uheapPlaceStrategy = sys_get_uheap_strategy();
		uheapPageAllocStart = USER_HEAP_START;
		uheapPageAllocBreak = USER_HEAP_START;
		__firstTimeFlag = 0;
	}
}
/************************************************************************************/

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

/**************************************************/
/* BLOCK ALLOCATOR */
/**************************************************/
//=================================
// [1] CREATE NEW BUDDY SPACE:
//=================================
void* create_buddy_space()
{
	//TODO: [PROJECT'26.IM#2] USER HEAP - [1] create_buddy_space
	void* va = malloc(PAGE_SIZE);

	if (va == NULL)
	{
		return NULL;
	}
	uint32 page = ((uint32)va - uheapPageAllocStart) / PAGE_SIZE;
	allocated_pages[page].isBuddy_System = 1;
	allocated_pages[page].number_of_pages = 1;

	return va;
	//Comment the following line
	//panic("create_buddy_space() is not implemented yet...!!");

}
//=================================
// [2] DELETE EXISTING BUDDY SPACE:
//=================================
void  delete_buddy_space(void *va)
{
	//TODO: [PROJECT'26.IM#2] USER HEAP - [2] delete_buddy_space
	if (va == NULL)
	{
		return;
	}
	uint32 page = ((uint32)va - uheapPageAllocStart) / PAGE_SIZE;
	allocated_pages[page].isBuddy_System = 0;

	free(va);
	//Comment the following line
	//panic("delete_buddy_space() is not implemented yet...!!");

}

/**************************************************/
/* PAGE ALLOCATOR */
/**************************************************/

void * getpages(uint32 num_pages){
	//First we need to check the free areas then check the uheapPageAllocBreak
	struct Area* free_area = LIST_FIRST(&Free_areas);
	struct Area* custom_fit = NULL;
	//If Free_area is not empty :
	// make a loop on the list and the pointer
	// should point to the (Maximum && >= pages no)
	// if exact fit (same pages no) found point to it then break ;
	while (free_area != NULL)
	{
		uint32 free_pages = free_area->pages;

		if (num_pages == free_pages)
		{
			//exact_fit
			custom_fit = free_area;
			break;
		}
		else if (num_pages < free_pages)
		{
			//worst_fit

			if (custom_fit == NULL || custom_fit->pages < free_area->pages)
			{
				custom_fit = free_area;
			}
		}
		free_area = LIST_NEXT(free_area);

	}
	//If Not found in free_area
	// extend  uheapPageAllocBreak ( If We Can ) else return Null ;
	uint32 start_va;

	if (custom_fit != NULL && custom_fit->pages == num_pages)
	{
		start_va = custom_fit->start_Vaddress;
		uint32 page_index = (start_va - uheapPageAllocStart) / PAGE_SIZE;
		allocated_pages[page_index].number_of_pages = num_pages;
		LIST_REMOVE(&Free_areas, custom_fit);
	}

	else if (custom_fit != NULL)
	{
		//worst fit
		start_va = custom_fit->start_Vaddress;
		uint32 page_index = (start_va - uheapPageAllocStart) / PAGE_SIZE;
		allocated_pages[page_index].number_of_pages = num_pages;
		//update the free_area
		uint32 new_va = start_va + (num_pages * PAGE_SIZE);
		uint32 new_pages = custom_fit->pages - num_pages;
		LIST_REMOVE(&Free_areas, custom_fit);

		uint32 new_page_index = (new_va - uheapPageAllocStart) / PAGE_SIZE;
		struct Area* new_area = &areas_pointers[new_page_index];
		new_area->start_Vaddress = new_va;
		new_area->pages = new_pages;
		LIST_INSERT_HEAD(&Free_areas, new_area);


	}
	else
	{
		//check if the size is ok
		if ((num_pages * PAGE_SIZE) > USER_HEAP_MAX -uheapPageAllocBreak)
		{
			return NULL;
		}
		// extend the uheapPageAllocBreak with size

		start_va = uheapPageAllocBreak;
		uheapPageAllocBreak += num_pages * PAGE_SIZE;

		uint32 page_index = (start_va - uheapPageAllocStart) / PAGE_SIZE;
		allocated_pages[page_index].number_of_pages = num_pages;

	}
	return (void*)start_va;

}
void returnpages(void *va, uint32 no_pages)
{
    uint32 start_va = (uint32)va;
	uint32 size = no_pages * PAGE_SIZE;
	uint32 page_position = ((uint32)start_va - uheapPageAllocStart) / PAGE_SIZE;
	uint32 next_address = start_va + (no_pages * PAGE_SIZE);
	uint32 prev_address = start_va ;
	//bool isBreak;
	allocated_pages[page_position].number_of_pages = 0;
	allocated_pages[page_position].isBuddy_System = 0;
		struct Area* free_area = LIST_FIRST(&Free_areas);
		struct Area* next = NULL;
		//free this allocation and loop on the list to check if next_add , prev_add in the virtual addresses
		// in case of next_add : check if next_add->start_va + pages = uheapPageAllocBreak then isBreak = 1 , no_pages += next_add->pages
		// in case of prev_add : start_va should be equal prev_add->start_va , no_pages += prev_add->pages

		while (free_area != NULL)
		{
			next = LIST_NEXT(free_area);
			if (free_area->start_Vaddress == next_address)
			{
				/*if (next_address + (free_area->pages * PAGE_SIZE) == uheapPageAllocBreak)
				{
					isBreak = 1;
				}*/

				no_pages += free_area->pages;
				LIST_REMOVE(&Free_areas, free_area);
			}
			else if (free_area->start_Vaddress + (free_area->pages * PAGE_SIZE) == prev_address)
			{

				no_pages += free_area->pages;
				start_va = free_area->start_Vaddress;
				LIST_REMOVE(&Free_areas, free_area);
			}
			free_area = next;
		}
		// add it to Free_areas with the start_va , no_pages variables don't forget to make values on allocated_pages = 0
		if (start_va + (no_pages * PAGE_SIZE) == uheapPageAllocBreak)
		{
			uheapPageAllocBreak = start_va;
		}
		else
		{
			uint32 start_page = (start_va - uheapPageAllocStart) / PAGE_SIZE;
			struct Area* new_area = &areas_pointers[start_page];
			new_area->start_Vaddress = start_va;
			new_area->pages = no_pages;
			LIST_INSERT_HEAD(&Free_areas, new_area);
		}
}
//=================================
// [3] ALLOCATE SPACE IN USER HEAP:
//=================================

void* malloc(uint32 size)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================
	//TODO: [PROJECT'26.IM#2] USER HEAP - [3] malloc
	if (size <= DYN_ALLOC_MAX_BLOCK_SIZE)
	{
		void* result = alloc_block(size);
			return result;
	}
	else
	{

		//Custom Fit strat 1) Exact Fit , 2) Worst fit , 3 ) Extend 4) Null
		// calculate the pages using size with Rounding up
		// call sys_allocate_user_mem() to mark the reserved space;
		if (size > USER_HEAP_MAX - uheapPageAllocBreak)
			{
				return NULL;
			}
		uint32 num_pages = ROUNDUP(size, PAGE_SIZE) / PAGE_SIZE;

		void *start_va=getpages(num_pages);
		sys_allocate_user_mem((uint32)start_va, num_pages * PAGE_SIZE);
		return (void*)start_va;
	}


	//Comment the following line
	//panic("free() is not implemented yet...!!");


}

//=================================
// [4] FREE SPACE FROM USER HEAP:
//=================================
void free(void* virtual_address)
{
	//TODO: [PROJECT'26.IM#2] USER HEAP - [5] free
	if (virtual_address == NULL || (uint32)virtual_address >= uheapPageAllocBreak || (uint32)virtual_address < uheapPageAllocStart)
	{
		panic("Uheap : Invalid va");
	}
	//calculate page position (va - uheapPageAllocStart)/ PAGE_SIZE get the data from allocated_pages[page position]
	uint32 page_position = ((uint32)virtual_address - uheapPageAllocStart) / PAGE_SIZE;

	if (!allocated_pages[page_position].number_of_pages)
	{
		panic("Uheap : Invalid va");
	}

	//get isBuddy_System flag using allocated_pages[page position].isBuddy_System
	//if the flag is 1 then use Free Block from dynamic alloc
	if (allocated_pages[page_position].isBuddy_System)
	{
		free_block(virtual_address);
		return;
	}
	if ((uint32)virtual_address % PAGE_SIZE != 0)
	{
		panic("Uheap : Invalid va");
	}
	// Make variables next_address -> va + pages , prev_address -> va - pages , start_va , no_pages , isBreak flag
	uint32 no_pages = allocated_pages[page_position].number_of_pages;
	int size=PAGE_SIZE*no_pages;
	returnpages(virtual_address,no_pages);
	// call sys_free_user_mem() if we get invalid address It should panic
	sys_free_user_mem((uint32)virtual_address,size) ;




	//Comment the following line
	//panic("malloc() is not implemented yet...!!");
}
//=================================
// [5] ALLOCATE SHARED VARIABLE:
//=================================
void* smalloc(char *sharedVarName, uint32 size, uint8 isWritable)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	if (size == 0) return NULL ;
	//==============================================================

	//TODO: [PROJECT'26.IM#6] SHARED MEMORY - [3] smalloc
	//Your code is here
	//Comment the following line
	//panic("smalloc() is not implemented yet...!!");
	//cprintf("smalloc: name=%s size=%u\n", sharedVarName, size);
	if (size > USER_HEAP_MAX - uheapPageAllocStart || sharedVarName == NULL) return NULL;
	int numOfPages=ROUNDUP(size, PAGE_SIZE) / PAGE_SIZE;
	void * va=getpages(numOfPages);
	if(va==NULL) return NULL;
	int ret=sys_create_shared_object(sharedVarName,size,isWritable,va);
	if(ret==E_SHARED_MEM_EXISTS||ret==E_NO_SHARE||ret==E_NO_SHARE_HANDLE||ret<0){
		returnpages(va,numOfPages);
		return NULL;
	}
	return va;
}

//========================================
// [6] SHARE ON ALLOCATED SHARED VARIABLE:
//========================================
void* sget(int32 ownerEnvID, char *sharedVarName)
{
	//==============================================================
	//DON'T CHANGE THIS CODE========================================
	uheap_init();
	//==============================================================

	//TODO: [PROJECT'26.IM#6] SHARED MEMORY - [5] sget
	//Your code is here
	//Comment the following line
	//panic("sget() is not implemented yet...!!");
	//cprintf("start sget: ownerenvid=%u sharedname=%s\n",ownerEnvID ,sharedVarName);
	int size=0;
	if(sharedVarName == NULL)return NULL;
	int shareID = sys_get_share_info(ownerEnvID, sharedVarName, &size);
	if(shareID==E_SHARED_MEM_NOT_EXISTS||size<=0||shareID<0) return NULL;
	if ((uint32)size > USER_HEAP_MAX - uheapPageAllocStart) return NULL;
	uint32 numOfPages = ROUNDUP((uint32)size, PAGE_SIZE) / PAGE_SIZE;
	void* va = getpages(numOfPages);
	if(va==NULL) return NULL;
	int ret = sys_get_shared_object(shareID, va);
	if(ret!=0){
		returnpages(va,numOfPages);
		return NULL;
	}
	//cprintf("end sget: ownerenvid=%u sharedname=%s\n",ownerEnvID ,sharedVarName);
	return va;
}


//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//
//=================================
// FREE SHARED VARIABLE:
//=================================
void sfree(void* virtual_address)
{
	//TODO: [PROJECT'26.BONUS#4] EXIT #2 - [3] Free Shared Variables (sfree)
	//Your code is here
	//Comment the following line
	panic("sfree() is not implemented yet...!!");
}
