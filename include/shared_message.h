#ifndef SHARED_MESSAGE_H
#define SHARED_MESSAGE_H

#include <semaphore.h>
#include <sys/types.h>

typedef struct {
    float value;
} message;

typedef struct {
    // shared data available for write (if free_slot == 1)
    sem_t free_slot;
    // shared data available for read (if ready == 1)
    sem_t ready;
    // message type
    u_int32_t kind;

    u_int32_t count;
    message values[];
} shared_message;

// init must be called only from producer
void shared_message_init(shared_message *shared);

void shared_message_send(shared_message *shared, message *src, int n);
int shared_message_recv(shared_message *shared, int shared_capacity, message *dst, int dst_capacity);

void shared_message_print_info(shared_message *shared);
int shared_message_wait_sem(sem_t *sem);

#endif
