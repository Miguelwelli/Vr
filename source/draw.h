#pragma once
#include <stdint.h>
#include <orbis/VideoOut.h>
#include "game.h"

/* Framebuffer overlay (PS4 linear buffers, captured from the
 * sceVideoOutRegisterBuffers hook). Returns 1 if an overlay is possible. */
int draw_available(void);

int draw_on_register(void * const *bufs, int32_t n,
                     const OrbisVideoOutBufferAttribute *attr, int32_t vo);

void draw_on_submit(int32_t vo, int32_t buf_idx);
