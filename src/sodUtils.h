#ifndef SODUTILS_H
#define SODUTILS_H
#include <stdint.h>
#include <stdbool.h>
typedef char c8;
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef float f32;
typedef double f64;
typedef long double f128;
#ifdef _DEBUG
    #define sodassert(x) assert(x)
#else
    #define sodassert(x)
#endif
char* boolToCStr(bool boolean);
void RaiseError(const char* msg);
bool isBufferEqual(void* buf1, u32 len1, void* buf2, u32 len2);
#define ArrayDecl(arrayName, dataType) typedef struct arrayName{ dataType* arr; u32 size, count; }arrayName; \
void arrayName##Resize(arrayName* arr, u64 newSize); \
void arrayName##Add(arrayName* arr, dataType obj); \
void arrayName##New(arrayName* arr, u32 size); \
void arrayName##Delete(arrayName* arr, u32 idx); \
dataType arrayName##Get(arrayName* arr, u32 idx); \
dataType* arrayName##GetPointer(arrayName* arr, u32 idx);
#define ArrayImpl(arrayName, dataType) \
void arrayName##Resize(arrayName* arr, u64 newSize) { \
    if (newSize < arr->count) RaiseError("shrink error"); \
    if (newSize == 0) RaiseError("Cant resize to 0"); \
    if (newSize > UINT32_MAX) RaiseError("UINT32_MAX passed by newSize."); \
    arr->arr = realloc(arr->arr, newSize * sizeof(dataType)); \
    if (newSize > arr->size) memset(&arr->arr[arr->size], 0, (newSize - arr->size) * sizeof(dataType)); \
    arr->size = newSize; \
} \
void arrayName##Add(arrayName* arr, dataType obj){ \
    if (arr->count == UINT32_MAX) RaiseError("UINT32_MAX REACHED! DAMN."); \
    if (arr->count >= arr->size) arrayName##Resize(arr, arr->size * 2); \
    arr->arr[arr->count++] = obj; \
} \
void arrayName##New(arrayName* arr, u32 size){ \
    *arr = (arrayName){ 0 }; \
    arr->size = size; \
    if (size != 0) arr->arr = calloc(size, sizeof(dataType)); \
} \
void arrayName##Delete(arrayName* arr, u32 idx) { \
    if (idx >= arr->count) RaiseError("Out-of-Bounds Access"); \
    arr->arr[idx] = arr->arr[--arr->count]; \
} \
dataType arrayName##Get(arrayName* arr, u32 idx){ \
    if (idx >= arr->count) RaiseError("Out-of-Bounds Access"); \
    return arr->arr[idx]; \
} \
dataType* arrayName##GetPointer(arrayName* arr, u32 idx){ \
    if (idx >= arr->count) RaiseError("Out-of-Bounds Access"); \
    return &arr->arr[idx]; \
}
ArrayDecl(c8Array, c8)
ArrayDecl(i8Array, i8)
ArrayDecl(i16Array, i16)
ArrayDecl(i32Array, i32)
ArrayDecl(i64Array, i64)
ArrayDecl(u8Array, u8)
ArrayDecl(u16Array, u16)
ArrayDecl(u32Array, u32)
ArrayDecl(u64Array, u64)
ArrayDecl(f32Array, f32)
ArrayDecl(f64Array, f64)
ArrayDecl(f128Array, f128)
ArrayDecl(voidPArray, void*)
i32 parseChar(c8 *p, c8 **q);
#endif