#ifndef VEC_H
#define VEC_H

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

// TODO: Rename dist() function into length().
// TODO: Implement common shader functions (smoothstep, mix, etc...)
// TODO: Implement common shader overloading.

typedef union vec3_t {
    struct {
        float x, y, z;
    };
    struct {
        float i, j, k;
    };
    struct {
        float width, height, depth;
    };
    float e[3];
} vec3_t;

typedef union vec4_t {
    struct {
        float x, y, z, w;
    };
    float e[4];
} vec4_t;

typedef union vec2_t {
    struct {
        float x, y;
    };
    struct {
        float u, v;
    };
    struct {
        float width, height;
    };
    float e[2];
} vec2_t;

typedef union ivec2_t {
    struct {
        int32_t x, y;
    };
    struct {
        int32_t u, v;
    };
    struct {
        int32_t width, height;
    };
    int32_t e[2];
} ivec2_t;

typedef struct aabb_t {
    union vec2_t position;
    union vec2_t size;
} aabb_t;

struct irect_t {
    union ivec2_t Min;
    union ivec2_t Max;
};

typedef struct rect_t {
    union vec2_t Min;
    union vec2_t Max;
} rect_t;

#ifdef __cplusplus
}
#endif
#endif // !VEC_H
