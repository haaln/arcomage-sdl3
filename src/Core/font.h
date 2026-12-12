#ifndef FONT_H
#define FONT_H
#ifdef __cplusplus
extern "C" {
#endif

struct renderer_t;

int font_load(const char *filename, float font_size);

int font_create_engine(struct renderer_t *renderer);

#ifdef __cplusplus
}
#endif
#endif
