#ifndef FONT_H
#define FONT_H

struct renderer_t;
struct TTF_TextEngine;

int font_load(const char *filename, float font_size = 16);

// bool font_load(SDL_Renderer *renderer, TTF_Font *ttf, const char *path, f32 font_size = 12.5);
// bool load_font(SDL_Renderer *renderer, font_asset_t *font, const char *path, SDL_Color Color);

int font_create_engine(renderer_t *renderer);

#endif
