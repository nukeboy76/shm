#include <stdbool.h>
#include <stdint.h>

#include <mpc.h>

#define PRECISION 1024
#define REF_POINT "(-0.5 0.5)"
#define INITIAL_ITERATIONS 1000

#define CALC_DEPTH 10000
#define SCALE 0.02
#define SIZE_X 100
#define SIZE_Y 100

#define OFFSET_X 0
#define OFFSET_Y 0


typedef struct {
    float x;
    float y;
} vec2;

typedef struct {
    mpc_t *ref_orbit;
    mpc_t ref_point;
} ref_resource;

void ref_resource_init(ref_resource *res, int orbit_len, char *ref_point_str);
void ref_resource_clear(ref_resource *res, int orbit_len);

uint32_t calc_ref_orbit(mpc_t ref_point, mpc_t *ref_orbit, uint32_t ref_orbit_len);

bool is_point_in_mandelbrot_set(vec2 point, vec2 *ref_orbit, uint32_t ref_orbit_len);

void ref_orbit_to_vec2(vec2 *dst, mpc_t *src, int n);
void ref_point_to_float(mpc_srcptr src, float *x, float *y);
