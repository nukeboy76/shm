#include <SDL3/SDL_stdinc.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>

typedef struct {
    float r;
    float g;
    float b;
    float a;
} Color;

const Color red_color = {
    .r = 1.,
    .a = 1.,
};
const Color green_color = {
    .g = 1.,
    .a = 1.,
};
const Color blue_color = {
    .b = 1.,
    .a = 1.,
};

const key_t key = 1337;


int main()
{
    Color default_color = {
        .a = 1.f
    };

    int shm_id = shmget(key, 1 * sizeof(Color), IPC_CREAT | 0666);
    printf("processor:  Shared memory id: %d\n", shm_id);

    Color *color_mem = shmat(shm_id, 0, 0);
    *color_mem = default_color;
    printf("processor:  Current color (RGBA):    %f    %f    %f    %f\n", color_mem->r, color_mem->g, color_mem->b, color_mem->a);
    sleep(5);

    for (int i = 0; i < 15; i++) {
        if (i % 3 == 0)
            *color_mem = red_color;
        else if (i % 3 == 1)
            *color_mem = green_color;
        else if (i % 3 == 2)
            *color_mem = blue_color;
        printf("processor:  Current color (RGBA):    %f    %f    %f    %f\n", color_mem->r, color_mem->g, color_mem->b, color_mem->a);
        sleep(1);
    }

    shmdt(color_mem);
    shmctl(shm_id, IPC_RMID, NULL);
    return 0;
}
