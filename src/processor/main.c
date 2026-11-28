#include <SDL3/SDL_stdinc.h>
#include <semaphore.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>

#include "shared_message.h"
#include "mandelbrot_math.h"

const key_t key = 1337;

int main() {
    int shm_id = shmget(key, sizeof(SHM_shared_message) + CALC_DEPTH * sizeof(SHM_point), IPC_CREAT | IPC_EXCL | 0666);
    printf("processor:  Shared memory id: %d\n", shm_id);
    if (shm_id == -1) {
        perror("shmget");
        return 0;
    }

    SHM_shared_message *shared = shmat(shm_id, 0, 0);
    if (shared == (void *)-1) {
        perror("shmat");
        return 0;
    }

    SHM_shared_message_init(shared);
    SHM_shared_message_print_info(shared);

    ref_resource res;
    ref_resource_init(&res, CALC_DEPTH, "(-0.5 0.5)");

    calc_ref_orbit(res.ref_point, res.ref_orbit, CALC_DEPTH);

    SHM_sem_wait(&shared->free_slot);

    shared->message.kind = SHM_TYPE_DATA;
    shared->message.count = CALC_DEPTH;
    ref_orbit_to_vec2((vec2*)shared->message.ref_orbit, res.ref_orbit, CALC_DEPTH);
    ref_point_to_float(
        res.ref_point,
        &shared->message.ref_point.x,
        &shared->message.ref_point.y
    );

    sem_post(&shared->ready);

    SHM_shared_message_print_info(shared);

    ref_resource_clear(&res, CALC_DEPTH);

    SHM_sem_wait(&shared->free_slot);

    shmdt(shared);
    shmctl(shm_id, IPC_RMID, NULL);
    return 0;
}
