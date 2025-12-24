#ifndef UTIL_MATH
#define UTIL_MATH

#include "Core/types.h"
#include "vec.h"
#include <SDL3/SDL_rect.h>

#ifndef MAX
#define MAX(a, b)                                                                                                      \
    ({                                                                                                                 \
        __typeof__(a) _a = (a);                                                                                        \
        __typeof__(b) _b = (b);                                                                                        \
        _a > _b ? _a : _b;                                                                                             \
    })
#endif

static inline bool is_point_inside_rect(const rect_t Rectangle, const vec2_t Point)
{
    bool Result =
        ((Point.x >= Rectangle.Min.x) && (Point.y >= Rectangle.Min.y) && (Point.x < Rectangle.Max.x) &&
         (Point.y < Rectangle.Max.y));

    return Result;
}

static inline bool is_point_inside_rect(const SDL_FRect Rectangle, const vec2_t Point)
{
    bool Result =
        ((Point.x >= Rectangle.x) && (Point.y >= Rectangle.y) && (Point.x < Rectangle.x + Rectangle.w) &&
         (Point.y < Rectangle.y + Rectangle.h));

    return Result;
}

static inline void extract_digits(i32 out_arr[], const i32 arr_len, const i32 num, i32 *out_num_len)
{
    i32 digits[arr_len];
    for(i32 i = 0; i < arr_len; i++)
        digits[i] = 0;

    *out_num_len = 0;
    i32 index = 0;
    i32 tmp = num;

    // Get digits
    if(num >= 10) {
#if 1
        while(index < arr_len && tmp >= 10) {
            i32 remainder = (i32)(tmp / 10);
            digits[index++] = tmp - (remainder * 10);
            tmp = remainder;
            (*out_num_len)++;
#else
        while(index < arr_len && tmp >= 10) {
            digits[index++] = tmp % 10;
            tmp /= 10;
            (*num_len)++;
#endif
        }
        digits[index] = (i32)tmp;
        (*out_num_len)++;
    } else {
        *out_num_len = 1;
        out_arr[0] = num;
        return;
    }

    // Reverse
    i32 tmp_index = index;
    for(i32 j = 0; j < *out_num_len; j++)
        out_arr[j] = digits[tmp_index--];
}

#endif // !UTIL_MATH
