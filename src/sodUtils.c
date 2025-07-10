#include "sodUtils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
ArrayImpl(c8Array, c8)
ArrayImpl(i8Array, i8)
ArrayImpl(i16Array, i16)
ArrayImpl(i32Array, i32)
ArrayImpl(i64Array, i64)
ArrayImpl(u8Array, u8)
ArrayImpl(u16Array, u16)
ArrayImpl(u32Array, u32)
ArrayImpl(u64Array, u64)
ArrayImpl(f32Array, f32)
ArrayImpl(f64Array, f64)
ArrayImpl(f128Array, f128)
ArrayImpl(voidPArray, void*)
bool isBufferEqual(void* buf1, u32 len1, void* buf2, u32 len2){ return len1 == len2 && !memcmp(buf1, buf2, len1); }
void RaiseError(const char* msg){
    // Este era util qnd era macro pq ai o __FILE__, __LINE__ e __func__ faziam sentido, mas como funcao 
    // eu posso simplesmente botar um breakpoint e fica muito melhor
    // printf("%s:%u::%s(), %s", __FILE__, __LINE__, __func__, msg);
    puts(msg);
    exit(1);
}