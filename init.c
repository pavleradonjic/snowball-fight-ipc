#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/wait.h>


enum{GRUDVE_TIM1_COUNT, GRUDVE_TIM1_SPACE, GRUDVE_TIM1_MUTEX, GRUDVE_TIM2_COUNT, GRUDVE_TIM2_SPACE, GRUDVE_TIM2_MUTEX, REZULTAT_MUTEX, PRIJAVLJENI_IGRACI};
#define SUDIJA_TIP 100
#define POMOCNIK_TIP 200

typedef struct Poruka
{
    long tip;
    int tim;
    pid_t igrac_pid;
    pid_t pomocnik_pid;
}Poruka;

int main()
{
    key_t key = ftok("./init.c", 1);
    int shm_id = shmget(key, 2 * sizeof(int), IPC_CREAT|0666);
    int *rezultat = (int *)shmat(shm_id, NULL, 0);
    rezultat[0] = 0;
    rezultat[1] = 0; //slucajno mi je rezultat za tim2 bio inicijalizovan na 1 
    int msg_id = msgget(key, IPC_CREAT|0666);
    int sem_id = semget(key, 8, IPC_CREAT|0666);

    semctl(sem_id, GRUDVE_TIM1_COUNT, SETVAL,  0);
    semctl(sem_id, GRUDVE_TIM1_SPACE, SETVAL,  0);
    semctl(sem_id, GRUDVE_TIM1_MUTEX, SETVAL,  1);
    semctl(sem_id, GRUDVE_TIM2_SPACE, SETVAL,  0);
    semctl(sem_id, GRUDVE_TIM2_COUNT, SETVAL,  0);
    semctl(sem_id, GRUDVE_TIM2_MUTEX, SETVAL,  1);
    semctl(sem_id, REZULTAT_MUTEX, SETVAL,  1);
    semctl(sem_id, PRIJAVLJENI_IGRACI, SETVAL,  0);

    return 0;
}