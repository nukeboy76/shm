#include <SDL3/SDL_stdinc.h>
#include <semaphore.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>

#include "shared_message.h"

#define N_ELEMENTS 1024

const key_t key = 1337;

int main() {
    int shm_id = shmget(key, sizeof(SHM_shared_message) + N_ELEMENTS * sizeof(SHM_message), IPC_CREAT | IPC_EXCL | 0666);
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

    sleep(5);

    for (int i = 0; i < 16; i++) {
        SHM_sem_wait(&shared->free_slot);

        shared->message.data[i%4].value += 1.;

        sem_post(&shared->ready);

        SHM_shared_message_print_info(shared);
    }

    shmdt(shared);
    shmctl(shm_id, IPC_RMID, NULL);
    return 0;
}
