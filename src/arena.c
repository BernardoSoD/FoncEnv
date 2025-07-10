#include "arena.h"
bool isPowerOfTwo(uintptr_t x){ return (x & (x - 1)) == 0; }
u8* alignType(Arena* a, u32 align, bool resize){
	u32 bkp = a->prev_offset;
	u8* ptr = ((resize) ? (DataAllocAlign(a, 0, align)) : (StackAllocAlign(a, 0, align)));
	a->prev_offset = bkp;
	return ptr;
}
uintptr_t alignForward(uintptr_t ptr, size_t align){
	assert(isPowerOfTwo(align));
	// Same as (ptr % a) but faster as 'a' is a power of two
	uintptr_t modulo = ptr & (align - 1);
	// If 'ptr' address is not aligned, push the address to the next value which is aligned
	if (modulo != 0) ptr += align - modulo;
	return ptr;
}
void ArenaInit_(Arena *a, void *backing_buffer, size_t backing_buffer_length) {
	a->buf = backing_buffer;
	a->buf_len = backing_buffer_length;
	a->curr_offset = 0;
	a->prev_offset = 0;
}
void *ArenaAllocAlign_(Arena *a, size_t size, size_t align, bool arenaResize) {
	// Align 'curr_offset' forward to the specified alignment
	uintptr_t curr_ptr = (uintptr_t)a->buf + a->curr_offset;
	uintptr_t offset = alignForward(curr_ptr, align);
	offset -= (uintptr_t)a->buf; // Change to relative offset
	if (offset + size > a->buf_len){
		if (!arenaResize) puts("Arena out of memory");
		do {
			if (a->buf_len == UINT32_MAX) puts("Arena reached out past UINT32_MAX what");
			u64 newLen = a->buf_len * 2;
			a->buf_len = __min(UINT32_MAX, newLen);
		}while (offset + size > a->buf_len);
		a->buf = realloc(a->buf, a->buf_len); //! NOTE: This only works for pointers that were malloced before this call!!!
	}
	u8 *ptr = &a->buf[offset];
	a->prev_offset = offset;
	a->curr_offset = offset + size;
	// memset(ptr, 0, size);
	return ptr;
}
void* ArenaAllocAlign__(Arena *a, size_t size, size_t align, bool resize){
	void* ret = ArenaAllocAlign_(a, size, align, resize);
	if (align > a->highestAlign) a->highestAlign = align;
	return ret;
}
void* StackAllocAlign(Arena* a, size_t size, size_t align){ return ArenaAllocAlign__(a, size, align, false); }
void* DataAllocAlign(Arena* a, size_t size, size_t align){ return ArenaAllocAlign__(a, size, align, true); }
void ArenaInit(Arena *a, void *backing_buffer, size_t backing_buffer_length){
	ArenaInit_(a, backing_buffer, backing_buffer_length);
	a->highestAlign = 1;
}