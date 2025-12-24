#ifndef PARTICLE_H
#define PARTICLE_H

#include "Core/pool.h"
#include "Core/types.h"
#include "Core/vec.h"
#include <SDL3/SDL_pixels.h>

#define MAX_ACTIVE_PARTICLES 1024

struct arena_t;
struct renderer_t;
struct pool_t;

typedef enum PARTICLE_TYPE {
    PARTICLE_NONE,
    PARTICLE_EMBER,
    PARTICLE_SMALL_EXPLOSION,
    PARTICLE_MEDIUM_EXPLOSION,
    PARTICLE_BIG_EXPLOSION,
} PARTICLE_TYPE;

typedef struct particle_t {
    PARTICLE_TYPE type;
    vec2_t position;
    vec2_t velocity;
    vec2_t acceleration;

    f32 age = 0.0F;      // The current age of the particle
    f32 lifespan = 1.0F; // Maximum duration of the particle

    SDL_Color color;

    bool exploded = false;

    // Obsolete; we dont use this. (we pass a copy of the particle instead)
    particle_t *operator=(const particle_t *other)
    {
        *this = *other;
        return this;
    }
} particle_t;

typedef struct particle_system_t {
    pool_t pool;
    i32 particle_count;
    // NOTE: Use linked list for children?
    particle_t *particles[MAX_ACTIVE_PARTICLES];
} particle_system_t;

/**
 *
 */
void particle_init_system(particle_system_t *particle_system, pool_t *VFXPool);

/**
 *
 */
void particle_update(particle_system_t *particle_system, float dt);

/**
 *
 */
void particle_spawn_explosion(particle_system_t *sys, particle_t parent);

/**
 * Clears all internal state and resets the internal allocator.
 */
void particle_system_reset(particle_system_t *particle_system);

#endif // !PARTICLE_H
