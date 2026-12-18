#ifndef SHM_H
#define SHM_H

#include <semaphore.h>
#include <stdatomic.h>
#include <stdint.h>
#include <sys/types.h>

#define SHM_TYPE_DATA 0x00
#define SHM_TYPE_STOP 0x01
#define SHM_TYPE_UNKNOWN 0x02

#define SHM_TOO_BIG 0x03
#define SHM_OK 0x04
#define SHM_SEMACQUIRE_ERROR 0x05

#define SHM_MAX_ELEMENTS 1000000000
#define SHM_COORD_SIZE 352


typedef struct {
    float x;
    float y;
} SHM_point;

typedef struct {
    // message type
    uint32_t kind;
    // number of elements
    uint32_t count;

    SHM_point ref_point;
    SHM_point ref_orbit[];
} SHM_message;

typedef struct {
    uint32_t kind;
    uint32_t count;
    char x[SHM_COORD_SIZE];
    char y[SHM_COORD_SIZE];
} SHM_request;

typedef struct {
    atomic_bool initialized;
    sem_t request_ready;
    SHM_request request;
    // shared data available for write (if free_slot == 1)
    sem_t free_slot;
    // shared data available for read (if ready == 1)
    sem_t ready;
    SHM_message message;
} SHM_shared_message;


// init must be called only from producer
int SHM_shared_message_init(SHM_shared_message *shared);
SHM_message *SHM_local_message_init(uint32_t len);

int SHM_send(SHM_shared_message *dst, SHM_message *src);
int SHM_recv(SHM_message *dst, SHM_shared_message *src, uint32_t capacity);

void SHM_shared_message_print_info(SHM_shared_message *shared);

int SHM_sem_wait(sem_t *sem);

#endif
