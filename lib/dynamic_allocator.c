/*
 * dynamic_allocator.c
 *
 *  Created on: Sep 21, 2023
 *      Author: HP
 */
#include <inc/assert.h>
#include <inc/string.h>
#include "../inc/dynamic_allocator.h"

/************************************************************************************/
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
//TODO: [PROJECT'26.GM#1] DYNAMIC ALLOCATOR - [0] GIVEN FUNCTIONS
//==================================
// [1] INITIALIZE BUDDY FREE LISTS:
//==================================
void buddy_init()
{
	//panic("buddy_init is not implemented yet");

	for (int l = BUDDY_LOWER_LEVEL; l <= BUDDY_UPPER_LEVEL; ++l)
	{
		LIST_INIT(&(freeBlockLists[l]));
	}
}
//====================================
// [2] PRINT SIZE OF FREE LISTS:
//====================================
void PrintFreeBlockLists()
{
	for (int i = BUDDY_LOWER_LEVEL; i <= BUDDY_UPPER_LEVEL; ++i)
	{
		cprintf("Level#%d: %d\n", i, LIST_SIZE(&freeBlockLists[i]));
	}
}
/************************************************************************************/

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//
//===========================
// [1] GET BLOCK SIZE:
//===========================
__inline__ uint32 get_block_size(void *va)
{
	//TODO: [PROJECT'26.GM#1] DYNAMIC ALLOCATOR - [1] get_block_size
	//Your code is here
	//Comment the following line
	//panic("get_block_size() not implemented");
	if(va==NULL)
		return 0;
	struct BlockMetaData *meta = (struct BlockMetaData *)va-1;
	uint32 L= meta->level;
	return 1<<L;
}
//===========================
// [2] ALLOCATE BLOCK:
//===========================
void *alloc_block(uint32 requiredSize)
{
	//TODO: [PROJECT'26.GM#1] DYNAMIC ALLOCATOR - [2] alloc_block
	//Your code is here
	//Comment the following line
	//panic("alloc_block() not implemented");
	uint32 needSize= requiredSize+META_DATA_SIZE;
	if(!requiredSize|| needSize>(1<<BUDDY_UPPER_LEVEL)) return NULL;
	for (int l = BUDDY_LOWER_LEVEL; l <= BUDDY_UPPER_LEVEL; ++l){
		if((1<<l)>=needSize){
			struct BlockMetaData *meta=getHoleByYasmin(l);
			if(meta==NULL) return NULL;
			meta->is_free=0;
			return (void*)(meta + 1);
		}
	}
	return NULL;

}
void *getHoleByYasmin(uint8 i){
	if(i==BUDDY_UPPER_LEVEL+1){
		return create_buddy_space();
	}
	if(LIST_SIZE(&freeBlockLists[i])==0){
		struct BlockMetaData *metaL= getHoleByYasmin(i+1);
		if(metaL==NULL) return NULL;
		metaL->level=i;
		struct BlockMetaData *metaR = (struct BlockMetaData *)((char *)metaL + (1 << i));
		metaR->level=i;
		metaR->is_free = 1;
		LIST_INSERT_HEAD(&freeBlockLists[i],metaR);
		return metaL;
	}
	struct BlockMetaData *meta= LIST_FIRST(&freeBlockLists[i]);
	LIST_REMOVE(&freeBlockLists[i],meta);
	return meta;
}
//===================================================
// [3] FREE BLOCK WITH COALESCING:
//===================================================
// if va is not Header

void free_block(void *va)
{
	//TODO: [PROJECT'26.GM#1] DYNAMIC ALLOCATOR - [3] free_block
	//Your code is here
	//Comment the following line
	//panic("free_block() not implemented");
	if(va==NULL)
		return;
	struct BlockMetaData *meta = (struct BlockMetaData *)va-1;
	meta->is_free=1;
	uint8 L= meta->level;
	freeHoleByYasmin(L,(struct BlockMetaData *)va-1);
}

void freeHoleByYasmin(uint8 L, void *va){
	if(L==BUDDY_UPPER_LEVEL+1){
		delete_buddy_space(va);
		return;
	}
	struct BlockMetaData *meta1 = (struct BlockMetaData *)((uint32)va^(1<<L));
	struct BlockMetaData *meta2 = (struct BlockMetaData *)va;
	if(meta1->is_free==0||meta1->level!=L){
		meta2->is_free=1;
		meta2->level=L;
		LIST_INSERT_HEAD(&freeBlockLists[L],meta2);
	}else{
		LIST_REMOVE(&freeBlockLists[L], meta1);
		struct BlockMetaData * block=(meta1<meta2?meta1:meta2);
		block->is_free=1;
		block->level=L+1;
		freeHoleByYasmin(L+1,block);
	}
}
//=================================================================================//
//============================== BONUS FUNCTION ===================================//
//=================================================================================//

//===========================
// [1] REALLOCATE BLOCK:
//===========================
void *realloc_block(void* va, uint32 newSize)
{
	//TODO: [PROJECT'26.BONUS#1] KERNEL REALLOC - realloc_block
		//Your code is here
		//Comment the following line
	//	panic("realloc_block() Not implemented yet");

	// like alloc_block
	if (va == NULL)
		return alloc_block(newSize);

	// like free_block
	if (newSize == 0)
	{
		free_block(va);
		return NULL;
	}

	uint32 oldDataSize = get_block_size(va) - META_DATA_SIZE;  // usable bytes without header

	// the current block is already enough: no need to move
	if (newSize <= oldDataSize)
		return va;

	// need a bigger block: allocate, copy, free
	void *ptr = alloc_block(newSize);
	if (ptr == NULL)
		return NULL;// old block stays valid

	memcpy(ptr, va, oldDataSize); // newSize > oldDataSize here, so copy all old data
	free_block(va);
	return ptr;
}
