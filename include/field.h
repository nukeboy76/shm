#ifndef FIELD_H
#define FIELD_H

#include <cglm/types-struct.h>
#include <cglm/types.h>
typedef struct Field Field;

Field create_field(int width, int height);

int get_width(Field *field);
int get_height(Field *field);
int get_scale(Field *field);
void set_scale(Field *field, float scale);

vec2s get_center(Field *field);
void set_center(Field *field, vec2s center);

vec2s screen_to_complex(Field *field, float x, float y);

#endif
