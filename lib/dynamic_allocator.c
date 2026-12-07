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
	struct BlockMetaData *ElmetaBeta3etElblock = (struct BlockMetaData *)va-1;
	uint32 L= ElmetaBeta3etElblock->level;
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
	uint32 ElsizeEllyme7tageno= requiredSize+META_DATA_SIZE;
	if(!requiredSize|| ElsizeEllyme7tageno>(1<<BUDDY_UPPER_LEVEL)) return NULL;
	for (int l = BUDDY_LOWER_LEVEL; l <= BUDDY_UPPER_LEVEL; ++l){
		if((1<<l)>=ElsizeEllyme7tageno){

			struct BlockMetaData *ElmetaBeta3etElblock=HaatElLevelbeta3elmota7h(l);

			if(ElmetaBeta3etElblock==NULL) return NULL;
			ElmetaBeta3etElblock->is_free=0;
			return (void*)(ElmetaBeta3etElblock + 1);
		}
	}
	return NULL;

}
void *HaatElLevelbeta3elmota7h(uint8 ra2amElLevel){
	if(ra2amElLevel==BUDDY_UPPER_LEVEL+1){
		return create_buddy_space();
	}
	if(LIST_SIZE(&freeBlockLists[ra2amElLevel])==0){
		struct BlockMetaData *metaL= HaatElLevelbeta3elmota7h(ra2amElLevel+1);
		if(metaL==NULL) return NULL;
		metaL->level=ra2amElLevel;
		struct BlockMetaData *metaR = (struct BlockMetaData *)((char *)metaL + (1 << ra2amElLevel));
		metaR->level=ra2amElLevel;
		metaR->is_free = 1;
		LIST_INSERT_HEAD(&freeBlockLists[ra2amElLevel],metaR);
		return metaL;
	}
	struct BlockMetaData *ElmetaBeta3etElblock= LIST_FIRST(&freeBlockLists[ra2amElLevel]);
	LIST_REMOVE(&freeBlockLists[ra2amElLevel],ElmetaBeta3etElblock);
	return ElmetaBeta3etElblock;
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
	struct BlockMetaData *ElmetaBeta3etElblock = (struct BlockMetaData *)va-1;
	ElmetaBeta3etElblock->is_free=1;
	uint8 L= ElmetaBeta3etElblock->level;
	Raga3ElblockFiElList(L,(struct BlockMetaData *)va-1);
}

void Raga3ElblockFiElList(uint8 L, void *va){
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
		Raga3ElblockFiElList(L+1,block);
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

	if (va == NULL)
			return alloc_block(newSize);


		if (newSize == 0)
		{
			free_block(va);
			return NULL;
		}

		uint32 oldDataSize = get_block_size(va) - META_DATA_SIZE;  // usable bytes (without header)

		// the current block is already big enough: no need to move
		if (newSize <= oldDataSize)
			return va;

		// need a bigger block: allocate, copy, free
		void *ptr = alloc_block(newSize);
		if (ptr == NULL)
			return NULL;                 // old block stays valid

		memcpy(ptr, va, oldDataSize);    // newSize > oldDataSize, so copy all old data
		free_block(va);
		return ptr;
}
