#ifndef INIT_H
#define INIT_H
#ifdef __cplusplus
extern "C" {
#endif

struct memory_t;
struct renderer_t;
struct platform_context_t;

void init(struct memory_t *memory, int argc, char **argv);
void begin_frame(struct memory_t *memory);
void update_and_render(struct memory_t *memory);
void end_frame(struct memory_t *memory);
void shutdown(struct memory_t *memory);

#ifdef __cplusplus
}
#endif
#endif // !INIT_H
