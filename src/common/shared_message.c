#include <errno.h>
#include <semaphore.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "shared_message.h"


int SHM_shared_message_init(SHM_shared_message *shared) {
    if (sem_init(&shared->free_slot, 1, 1) == -1) return -1;
    if (sem_init(&shared->ready, 1, 0) == -1) {
        sem_destroy(&shared->free_slot);
        return -1;
    }
    if (sem_init(&shared->request_ready, 1, 0) == -1) {
        sem_destroy(&shared->ready);
        sem_destroy(&shared->free_slot);
        return -1;
    }
    atomic_store_explicit(&shared->initialized, true, memory_order_release);
    return 0;
}

SHM_message *SHM_local_message_init(uint32_t len) {
    SHM_message *local = malloc(
        sizeof(SHM_message) + len * sizeof(SHM_point)
    );

    if (local == NULL) {
        return NULL;
    }

    local->kind = 0;
    local->count = len;
    local->ref_point = (SHM_point){0};

    return local;
}

int SHM_sem_wait(sem_t *sem)
{
    for (;;) {
        if (sem_wait(sem) == 0) {
            return 0;
        }

        if (errno != EINTR) {
            return -1;
        }
    }
}

int SHM_send(SHM_shared_message *dst, SHM_message *src) {
    if (SHM_sem_wait(&dst->free_slot) == -1) {
        return SHM_SEMACQUIRE_ERROR;
    }

    uint32_t n = src->count;
    if (n > SHM_MAX_ELEMENTS) {
        sem_post(&dst->free_slot);
        return SHM_TOO_BIG;
    }

    memcpy(
        &dst->message,
        src,
        sizeof(SHM_message) + (size_t)src->count * sizeof(SHM_point)
    );
    sem_post(&dst->ready);

    return SHM_OK;
}

int SHM_recv(SHM_message *dst, SHM_shared_message *src, uint32_t capacity) {
    if (SHM_sem_wait(&src->ready) == -1) {
        return SHM_SEMACQUIRE_ERROR;
    }

    if (src->message.kind == SHM_TYPE_DATA) {
        uint32_t n = src->message.count;
        if (n > capacity || n > SHM_MAX_ELEMENTS) {
            sem_post(&src->free_slot);
            return SHM_TOO_BIG;
        } else {
            memcpy(
                dst,
                &src->message,
                sizeof(SHM_message) + (size_t)src->message.count * sizeof(SHM_point)
            );
        }

        sem_post(&src->free_slot);
        return SHM_TYPE_DATA;
    } else if (src->message.kind == SHM_TYPE_STOP) {
        sem_post(&src->free_slot);
        return SHM_TYPE_STOP;
    } else {
        sem_post(&src->free_slot);
        return SHM_TYPE_UNKNOWN;
    }
}

void SHM_shared_message_print_info(SHM_shared_message *shared) {
    int free_slot_value, ready_value = 0;
    printf(
        "shared memory values: free_slot=%d ready=%d stop=%d ref_point=(%f %f)\n",
        sem_getvalue(&shared->free_slot, &free_slot_value),
        sem_getvalue(&shared->ready, &ready_value),
        shared->message.kind,
        shared->message.ref_point.x,
        shared->message.ref_point.y
    );
};
