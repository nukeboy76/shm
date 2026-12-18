#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include <mpc.h>

#include "mandelbrot_math.h"


void ref_resource_init(ref_resource *res, int orbit_len, char *ref_point_str) {
    res->ref_orbit = malloc(orbit_len * sizeof(mpc_t));
    for (int i = 0; i < orbit_len; i++) {
        mpc_init2(res->ref_orbit[i], PRECISION);
    }

    mpc_init2(res->ref_point, PRECISION);
    mpc_set_str(res->ref_point, ref_point_str, 10, MPC_RNDNN);
}

void ref_resource_clear(ref_resource *res, int orbit_len) {
    mpc_clear(res->ref_point);

    for (int i = 0; i < orbit_len; i++) {
        mpc_clear(res->ref_orbit[i]);
    }

    free(res->ref_orbit);
}

uint32_t calc_ref_orbit(mpc_t ref_point, mpc_t *ref_orbit, uint32_t ref_orbit_len) {
    if (ref_orbit_len == 0) {
        return 0;
    }

    mpc_set_d_d(ref_orbit[0], 0., 0., MPC_RNDNN);

    mpfr_t norm;
    mpfr_init2(norm, PRECISION);

    for (uint32_t i = 1; i < ref_orbit_len; i++) {
        mpc_sqr(ref_orbit[i], ref_orbit[i-1], MPC_RNDNN);
        mpc_add(ref_orbit[i], ref_orbit[i], ref_point, MPC_RNDNN);
        mpc_norm(norm, ref_orbit[i], MPFR_RNDN);
        if (mpfr_cmp_ui(norm, 4) > 0) {
            mpfr_clear(norm);
            return i + 1;
        }
    }

    mpfr_clear(norm);
    return ref_orbit_len;
}

bool is_point_in_mandelbrot_set(vec2 point, vec2 *ref_orbit, uint32_t ref_orbit_len) {
    float v_next,
          u_next,
          v_prev = 0.,
          u_prev = 0.;

    vec2 dc = {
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

void ref_orbit_to_vec2(vec2 *dst, mpc_t *src, int orbit_len) {
    for (int i = 0; i < orbit_len; i++) {
        dst[i].x = mpfr_get_flt(mpc_realref(src[i]), MPFR_RNDN);
        dst[i].y = mpfr_get_flt(mpc_imagref(src[i]), MPFR_RNDN);
    }
}

void ref_point_to_float(mpc_srcptr src, float *x, float *y) {
    *x = mpfr_get_flt(mpc_realref(src), MPFR_RNDN);
    *y = mpfr_get_flt(mpc_imagref(src), MPFR_RNDN);
}
