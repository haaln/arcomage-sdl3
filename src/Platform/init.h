#ifndef INIT_H
#define INIT_H

struct memory_t;
struct renderer_t;
struct platform_context_t;

int render_init(renderer_t *renderer, platform_context_t *platform_context);
void platform_init();

#endif // !INIT_H
