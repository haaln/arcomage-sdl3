#include "particle.h"
#include "Core/StdAfx.h"

#include <random>

#define PARTICLE_GRAVITY 9.82F
#define FRICTION_DRAG    0.0001F
#define FRICTION_LIQUID  0.0F
#define MATH_PI          3.1415926535897932F

// Forward declare
static void particle_delete(particle_system_t *system, particle_t *particle);

void particle_init_system(particle_system_t *particle_system, pool_t *VFXPool)
{
    particle_system->pool = *VFXPool;

    return;
}

static i32 g_fail_counter;

static bool particle_add(particle_system_t *ParticleSystem, particle_t Particle)
{
    if(ParticleSystem->particle_count >= MAX_ACTIVE_PARTICLES) {
        LOG_ERROR("Failed to add particle, particle system is full [%d/3]\n", g_fail_counter);
        g_fail_counter++;
        if(g_fail_counter > 2) {
            particle_system_reset(ParticleSystem);
            g_fail_counter = 0;
            LOG_INFO("Resetting particle system.\n");
        }
        return false;
    }

    particle_t *p = (particle_t *)pool_alloc(&ParticleSystem->pool);

    // TODO: find better way.
    p->position = Particle.position;
    p->type = Particle.type;
    p->acceleration = Particle.acceleration;
    p->velocity = Particle.velocity;
    p->lifespan = Particle.lifespan;
    p->age = Particle.age;
    p->color = Particle.color;

    if(p == nullptr) {
        LOG_ERROR("Failed to alloc memory for particle\n");
        return false;
    }

    ASSERT(p->type != PARTICLE_NONE && "Invalid particle: type cannot be NONE");

    ParticleSystem->particles[ParticleSystem->particle_count] = p;
    ParticleSystem->particle_count++;
    return true;
}

// TODO: Implement without getting std::s
static std::random_device rd;
static std::mt19937 gen(rd());
static f32 random_float(f32 min, f32 max)
{
    std::uniform_real_distribution<f32> dis(min, max);

    return dis(gen);
}

/**
 * This function spawns an explosion, spawning sub-particles with smaller size. The amount depends on the type of
 * particle.
 *
 * TODO: Needs refactoring, this is hacky and not extensible.
 */
void particle_spawn_explosion(particle_system_t *sys, particle_t parent)
{
    i32 count = 1;
    switch(parent.type) {
    case PARTICLE_BIG_EXPLOSION: break;
    case PARTICLE_MEDIUM_EXPLOSION: count = 8; break;
    case PARTICLE_SMALL_EXPLOSION: count = 16; break;
    case PARTICLE_EMBER: count = 32; break;
    default: break;
    }

    if(!parent.exploded) {
        parent.exploded = true; // That's rough.
        particle_t sub_particle = parent;

        // demote particle
        sub_particle.type != PARTICLE_EMBER ? sub_particle.type = (PARTICLE_TYPE)(parent.type - 1)
                                            : sub_particle.type = PARTICLE_EMBER;
        ASSERT(sub_particle.type != PARTICLE_NONE);

        particle_spawn_explosion(sys, sub_particle);
    }

    for(int i = 0; i < count; i++) {
        particle_t p = parent;

        p.type = parent.type;

        p.position = parent.position;

        f32 angle = random_float(0, 2 * MATH_PI);
        f32 speed = random_float(40, 190);

        p.velocity.x = cosf(angle) * speed;
        p.velocity.y = sinf(angle) * speed;

        p.lifespan = random_float(0.8f, 1.0f);
        p.age = 0.0f;

        p.color = parent.color;

        particle_add(sys, p);
    }
}

static void particle_update_physicis(particle_t *particle, f32 dt)
{
    particle->acceleration.y = PARTICLE_GRAVITY * 12; // FIXME: Magic.
    f64 c = FRICTION_DRAG;
    f64 c0 = (particle->velocity.x > 0.0) ? -c : +c;

    particle->acceleration.x += particle->velocity.x * particle->velocity.x * c0;

    if(particle->velocity.y > 0.0)
        c0 = -c;
    else
        c0 = +c;

    particle->acceleration.y += particle->velocity.y * particle->velocity.y * c0;

    // friction in liquid/gas
    c = FRICTION_LIQUID;
    particle->acceleration.x -= particle->velocity.x * particle->velocity.x * particle->velocity.x * c;
    particle->acceleration.y -= particle->velocity.y * particle->velocity.y * particle->velocity.y * c;

    // D'ALembert
    particle->velocity.x += particle->acceleration.x * dt;
    particle->velocity.y += particle->acceleration.y * dt;
    particle->position.x += particle->velocity.x * dt;
    particle->position.y += particle->velocity.y * dt;

    // reset acceleration
    particle->acceleration.x = 0.0;
    particle->acceleration.y = 0.0;
}

void particle_update(particle_system_t *particle_system, f32 dt)
{
    for(i32 i = 0; i < MAX_ACTIVE_PARTICLES; i++) {
        particle_t *particle = particle_system->particles[i];
        if(!particle) continue;

        // check if particle has spawned smaller particles (i.e. if it has exploded)
        // (if not exploded -> particle_spawn_explosion(); Particle->exploded = true;
        // if(!particle->exploded) particle_spawn_explosion(particle_system, *particle);

        particle_update_physicis(particle, dt);

        particle->age += dt;
        if(particle->age >= particle->lifespan) {
            particle_delete(particle_system, particle);
            particle_system->particles[i] = NULL; // hack to get around operator overload
        }
    }
}

/**
 * TODO: change function to shift particles so that the array doesnt have holes.
 * DONT USE, old function left from time when particle was not inlined.
 */
static void particle_delete(particle_system_t *system, particle_t *particle)
{

    ASSERT(system->particle_count == system->pool.chunks_in_use);

    pool_free(&system->pool, particle);

    system->particle_count--;

    ASSERT(system->particle_count >= 0);
    return;
}

void particle_system_reset(particle_system_t *particle_system)
{
    pool_free_all(&particle_system->pool);
    memset(particle_system->particles, 0, MAX_ACTIVE_PARTICLES * sizeof(void *));
    particle_system->particle_count = 0;
}
