#include <cglm/types-struct.h>
#include <cglm/types.h>

#include "field.h"

struct Field {
    int width;
    int height;
    float scale;
    vec2s center;
};

Field create_field(int width, int height) {
    Field field = {
        .width = width,
        .height = height,
    };
    return field;
}

int get_width(Field *field) { return field->width; }
int get_height(Field *field) { return field->height; }
int get_scale(Field *field) { return field->scale; }
void set_scale(Field *field, float scale) { field->scale = scale; }

vec2s get_center(Field *field) {
    return field->center;
}

void set_center(Field *field, vec2s center) {
    field->center = center;
}

vec2s screen_to_complex(Field *field, float x, float y) {
    vec2s world  = {
        .x = (x - (float)(field->width) / 2) * field->scale,
        .y = ((float)(field->height) / 2 - y) * field->scale,
    };
    return world;
}
