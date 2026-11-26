#include <errno.h>
#include <semaphore.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "shared_message.h"

#define SHARED_MESSAGE_TYPE_DATA 0x00
#define SHARED_MESSAGE_TYPE_STOP 0x01
#define SHARED_MESSAGE_TYPE_UNKNOWN 0x02
#define SHARED_MESSAGE_TOO_BIG 0x03


void shared_message_init(shared_message *shared) {
    sem_init(&shared->free_slot, 1, 1);
    sem_init(&shared->ready, 1, 0);
}

int shared_message_wait_sem(sem_t *sem)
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

void shared_message_send(shared_message *shared, message *src, int n) {
    shared_message_wait_sem(&shared->free_slot);
    memcpy(shared->values, src, (size_t)n * sizeof(*src));
    sem_post(&shared->ready);
}

int shared_message_recv(shared_message *shared, int shared_capacity, message *dst, int dst_capacity) {
    shared_message_wait_sem(&shared->ready);
    if (shared->kind == SHARED_MESSAGE_TYPE_DATA) {
        int n = shared->count;
        if (n > shared_capacity || n > dst_capacity) {
            return SHARED_MESSAGE_TOO_BIG;
        } else {
            memcpy(dst, shared->values, (size_t)shared->count * sizeof(*dst));
        }

        sem_post(&shared->free_slot);
        return SHARED_MESSAGE_TYPE_DATA;
    } else if (shared->kind == SHARED_MESSAGE_TYPE_STOP) {
        sem_post(&shared->free_slot);
        return SHARED_MESSAGE_TYPE_STOP;
    } else {
        return SHARED_MESSAGE_TYPE_UNKNOWN;
    }
}

void shared_message_print_info(shared_message *shared) {
    int free_slot_value, ready_value = 0;
    printf(
        "shared memory values: free_slot=%d ready=%d stop=%d\ndata: %f %f %f %f\n",
        sem_getvalue(&shared->free_slot, &free_slot_value),
        sem_getvalue(&shared->ready, &ready_value),
        shared->kind,
        shared->values[0].value,
        shared->values[1].value,
        shared->values[2].value,
        shared->values[3].value
    );
};
