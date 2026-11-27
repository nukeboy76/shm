#include <stdbool.h>
#include <cglm/types-struct.h>
#include <cglm/types.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#define CALC_DEPTH 10000
#define SCALE 0.02
#define SIZE_X 200
#define SIZE_Y 200

#define OFFSET_X 0
#define OFFSET_Y 0


void calc_ref_orbit(vec2s ref_point, vec2s *ref_orbit, uint32_t ref_orbit_len) {
    if (ref_orbit_len <= 0) {
        return;
    }

    float x_next, y_next, x_prev = 0., y_prev = 0.;
    ref_orbit[0].x = 0.;
    ref_orbit[0].y = 0.;

    for (uint32_t i = 1; i < ref_orbit_len; i++) {
        x_next = x_prev * x_prev - y_prev * y_prev + ref_point.x;
        y_next = 2 * x_prev * y_prev + ref_point.y;
        x_prev = x_next;
        y_prev = y_next;

        ref_orbit[i].x = x_next;
        ref_orbit[i].y = y_next;
    }
}

bool is_point_in_mandelbrot_set(vec2s point, vec2s *ref_orbit, uint32_t ref_orbit_len) {
    float v_next,
          u_next,
          v_prev = 0.,
          u_prev = 0.;

    vec2s dc = {
        .x = point.x - ref_orbit[1].x,
        .y = point.y - ref_orbit[1].y,
    };

    for (uint32_t i = 0; i < ref_orbit_len - 1; i++) {
        u_next = 2 * (ref_orbit[i].x * u_prev - ref_orbit[i].y * v_prev)
            + u_prev * u_prev - v_prev * v_prev + dc.x;

        v_next = 2 * (ref_orbit[i].x * v_prev + ref_orbit[i].y * u_prev)
            + 2 * u_prev * v_prev + dc.y;

        if ((ref_orbit[i+1].x + u_next) * (ref_orbit[i+1].x + u_next) + (ref_orbit[i+1].y + v_next) * (ref_orbit[i+1].y + v_next) > 4) {
            return false;
        }

        v_prev = v_next;
        u_prev = u_next;
    }

    return true;
}

int main() {
    vec2s *ref_orbit = malloc(CALC_DEPTH * sizeof(vec2s));
    vec2s ref_point = {
        .x = -0.75f,
        .y = 0.0f,
    };
    calc_ref_orbit(ref_point, ref_orbit, CALC_DEPTH);

    for (int row = 0; row < SIZE_Y; row++) {
        for (int col = 0; col < SIZE_X; col++) {
            vec2s point = {
                .x = ((float)col - (float)(SIZE_X) / 2. + OFFSET_X) * SCALE,
                .y = ((float)(SIZE_Y) / 2. - (float)row + OFFSET_Y) * SCALE,
            };
            if (is_point_in_mandelbrot_set(point, ref_orbit, CALC_DEPTH)) {
                printf("██");
            } else {
                printf("  ");
            }
        }
        printf("\n");
    }

    free(ref_orbit);
}
