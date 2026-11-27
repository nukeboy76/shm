#include <stdbool.h>
#include <cglm/types-struct.h>
#include <cglm/types.h>
#include <stdio.h>

#define CALC_DEPTH 1000
#define SCALE 0.025
#define SIZE_X 100
#define SIZE_Y 100

#define OFFSET_X 1
#define OFFSET_Y 1


bool is_point_in_mandelbrot_set(vec2s p) {
    float x_next, y_next, x_prev = 0., y_prev = 0.;

    for (int i = 0; i < CALC_DEPTH; i++) {
        x_next = x_prev * x_prev - y_prev * y_prev + p.x;
        y_next = 2 * x_prev * y_prev + p.y;
        if (x_next * x_next + y_next * y_next > 4) {
            return false;
        }
        x_prev = x_next;
        y_prev = y_next;
    }

    return true;
}

int main() {
    for (int row = 0; row < SIZE_Y; row++) {
        for (int col = 0; col < SIZE_X; col++) {
            vec2s point = {
                .x = ((float)col - (float)(SIZE_X) / 2. + OFFSET_X) * SCALE,
                .y = ((float)(SIZE_Y) / 2. - (float)row + OFFSET_Y) * SCALE,
            };
            if (is_point_in_mandelbrot_set(point)) {
                printf("██");
            } else {
                printf("  ");
            }
        }
        printf("\n");
    }
}
