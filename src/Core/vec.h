#ifndef VEC_H
#define VEC_H

#include <math.h>

// TODO: Rename dist() function into length().
// TODO: Implement common shader functions (smoothstep, mix, etc...)
// TODO: Implement common shader overloading.

// FIXME: Does not cover overflow conditions on .length()
// Use asserts?

union vec3_t {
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

    // Euclidean distance
    float dist()
    {
        float result = sqrtf(x * x + y * y + z * z);
        return result;
    }

    // Euclidean distance squared
    float dist_sq()
    {
        float result = (x * x + y * y + z * z);
        return result;
    }
};

union vec4_t {
    struct {
        float x, y, z, w;
    };
    float e[4];

    vec4_t operator+(vec4_t &other)
    {
        vec4_t result = {
            .x = this->x + other.x, .y = this->y + other.y, .z = this->z + other.z, .w = this->w + other.w
        };
        return result;
    }
    vec4_t operator-(vec4_t &other)
    {
        vec4_t result = {
            .x = this->x - other.x, .y = this->y - other.y, .z = this->z - other.w, .w = this->w - other.w
        };
        return result;
    }

    // Euclidean distance
    float dist()
    {
        float result = sqrtf(x * x + y * y + z * z + w * w);
        return result;
    }

    // Euclidean distance squared
    float dist_sq()
    {
        float result = (x * x + y * y + z * z + w * w);
        return result;
    }
};

union vec2_t {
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

    vec2_t operator+(vec2_t &other)
    {
        vec2_t result = { .x = x + other.x, .y = y + other.y };
        return result;
    }

    vec2_t operator-(vec2_t &other)
    {
        vec2_t result = { .x = x - other.x, .y = y - other.y };
        return result;
    }

    // Euclidean distance
    float dist()
    {
        float result = hypotf(x * x, y * y);
        return result;
    }

    // Euclidean distance squared
    float dist_sq()
    {
        float result = (x * x + y * y);
        return result;
    }
};

union ivec2_t {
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
};

typedef struct aabb_t {
    vec2_t position;
    vec2_t size;
} aabb_t;

struct irect_t {
    ivec2_t Min;
    ivec2_t Max;
};

typedef struct rect_t {
    vec2_t Min;
    vec2_t Max;
} rect_t;

#endif // !VEC_H
