#ifndef NOVA_WORKSPACE_H
#define NOVA_WORKSPACE_H
#include <stdint.h>
#include <stddef.h>
enum { NOVA_TEXT_CAP = 1024, NOVA_CANVAS_W = 128, NOVA_CANVAS_H = 80 };
struct nova_document {
  unsigned char bytes[NOVA_TEXT_CAP];
  size_t len, caret;
};
int nova_insert(struct nova_document*, unsigned char);
int nova_backspace(struct nova_document*);
void nova_move(struct nova_document*, int);
void nova_snapshot(struct nova_document*, const struct nova_document*);
struct nova_sketch {uint8_t pixels[NOVA_CANVAS_H][NOVA_CANVAS_W];};
int nova_draw_stroke(struct nova_sketch*, int, int, int, int, uint8_t);
enum { NOVA_CALC_MAX = 99999999 };
struct nova_calculator {
  int32_t value, left;
  char op;
  uint8_t phase, error;
};
int nova_calc_press(struct nova_calculator*, char);
void nova_calc_text(const struct nova_calculator*, char out[24]);
#endif
