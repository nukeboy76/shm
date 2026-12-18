#include <semaphore.h>
#include <stdio.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>

#include "mandelbrot_math.h"
#include "shared_message.h"

const key_t key = 1337;

int main() {
    int shm_id = shmget(key, sizeof(SHM_shared_message) + CALC_DEPTH * sizeof(SHM_point), IPC_CREAT | IPC_EXCL | 0666);
    printf("processor:  Shared memory id: %d\n", shm_id);
    if (shm_id == -1) {
        perror("shmget");
        return 1;
    }

    SHM_shared_message *shared = shmat(shm_id, 0, 0);
    if (shared == (void *)-1) {
        perror("shmat");
        shmctl(shm_id, IPC_RMID, NULL);
        return 1;
    }

    if (SHM_shared_message_init(shared) == -1) {
        perror("sem_init");
        shmdt(shared);
        shmctl(shm_id, IPC_RMID, NULL);
        return 1;
    }
    SHM_shared_message_print_info(shared);

    ref_resource res;
    ref_resource_init(&res, CALC_DEPTH, REF_POINT);

    uint32_t count = INITIAL_ITERATIONS + 1;
    int status = 0;
    for (;;) {
        if (SHM_sem_wait(&shared->free_slot) == -1) {
            status = 1;
            break;
        }

        shared->message.kind = SHM_TYPE_DATA;
        shared->message.count = calc_ref_orbit(res.ref_point, res.ref_orbit, count);
        ref_orbit_to_vec2((vec2 *)shared->message.ref_orbit, res.ref_orbit, shared->message.count);
        ref_point_to_float(res.ref_point, &shared->message.ref_point.x, &shared->message.ref_point.y);
        sem_post(&shared->ready);

        if (SHM_sem_wait(&shared->request_ready) == -1) {
            status = 1;
            break;
        }

        if (shared->request.kind == SHM_TYPE_STOP) break;

        count = shared->request.count;
        if (count < 2 || count > CALC_DEPTH ||
            mpfr_set_str(mpc_realref(res.ref_point), shared->request.x, 10, MPFR_RNDN) != 0 ||
            mpfr_set_str(mpc_imagref(res.ref_point), shared->request.y, 10, MPFR_RNDN) != 0 ||
            !mpfr_number_p(mpc_realref(res.ref_point)) || !mpfr_number_p(mpc_imagref(res.ref_point))) {
            if (SHM_sem_wait(&shared->free_slot) == 0) {
                shared->message.kind = SHM_TYPE_STOP;
                sem_post(&shared->ready);
            }
            status = 1;
            break;
        }
    }

    ref_resource_clear(&res, CALC_DEPTH);
    shmdt(shared);
    shmctl(shm_id, IPC_RMID, NULL);
    return status;
}
