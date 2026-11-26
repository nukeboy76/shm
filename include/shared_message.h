#ifndef SHM_H
#define SHM_H

#include <semaphore.h>
#include <sys/types.h>
#include <stdint.h>

#define SHM_TYPE_DATA 0x00
#define SHM_TYPE_STOP 0x01
#define SHM_TYPE_UNKNOWN 0x02

#define SHM_TOO_BIG 0x03
#define SHM_OK 0x04
#define SHM_SEMACQUIRE_ERROR 0x05

#define SHM_MAX_ELEMENTS 4


typedef struct {
    float value;
} SHM_element;

typedef struct {
    // message type
    uint32_t kind;
    // number of elements
    uint32_t count;

    SHM_element data[];
} SHM_message;

typedef struct {
    // shared data available for write (if free_slot == 1)
    sem_t free_slot;
    // shared data available for read (if ready == 1)
    sem_t ready;
    SHM_message message;
} SHM_shared_message;


// init must be called only from producer
void SHM_shared_message_init(SHM_shared_message *shared);

int SHM_send(SHM_shared_message *dst, SHM_message *src);
int SHM_recv(SHM_message *dst, SHM_shared_message *src);

void shared_message_print_info(SHM_shared_message *shared);

int shared_message_wait_sem(sem_t *sem);

#endif
