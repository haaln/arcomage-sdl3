#ifndef TYPES_H
#define TYPES_H
#ifdef __cplusplus
extern "C" {
#endif

#include <stdalign.h>
#include <stdbool.h>
#include <stdint.h>

#define EXPORT(x)
#define MAX_CARDS         102
#define MAX_CARDS_IN_HAND 6

typedef double f64;
typedef float f32;
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef u8 b8;
typedef uint16_t b16;
typedef uint32_t b32;
typedef uint64_t b64;

typedef struct string_t {
    i64 length;
    char *data;
} string_t;

#ifdef __cplusplus
}
#endif
#endif // TYPES_H
