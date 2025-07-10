#ifndef ARENA_H
#define ARENA_H
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "sodUtils.h"
// This is simply a linear allocator
typedef struct Arena{
	u8 *buf;
	u32 buf_len, curr_offset, prev_offset;
	u32 highestAlign;
}Arena;
void ArenaInit_(Arena *a, void *backing_buffer, size_t backing_buffer_length);
void *ArenaAllocAlign_(Arena *a, size_t size, size_t align, bool arenaResize);
u8* alignType(Arena* a, u32 align, bool resize);
uintptr_t alignForward(uintptr_t ptr, size_t align);
bool isPowerOfTwo(uintptr_t x);
void* ArenaAllocAlign__(Arena *a, size_t size, size_t align, bool resize);
void* StackAllocAlign(Arena* a, size_t size, size_t align);
void* DataAllocAlign(Arena* a, size_t size, size_t align);
void ArenaInit(Arena *a, void *backing_buffer, size_t backing_buffer_length);
// void ArenaFree(Arena *a);
#endif