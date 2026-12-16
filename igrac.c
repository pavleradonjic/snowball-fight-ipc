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

#define MSG_SIZE sizeof(poruka)-sizeof(long)

int main()
{
    key_t key = ftok("./init.c", 1);
    int shm_id = shmget(key, 2 * sizeof(int), IPC_CREAT|0666);
    int *rezultat = (int *)shmat(shm_id, NULL, 0);
    //rezultat[0] = 0;  //ostao prekopiran deo koda iz fajla init.c, 
    //rezultat[0] = 1;  //pa je rezultat uvek stavljan na 0:1
    int msg_id = msgget(key, IPC_CREAT|0666);
    int sem_id = semget(key, 8, IPC_CREAT|0666);

    Poruka poruka;
    
    struct sembuf P1_PRIJAVLJENI_IGRACI = {PRIJAVLJENI_IGRACI, -1, 0};
    struct sembuf P1_GRUDVE_TIM1_COUNT = {GRUDVE_TIM1_COUNT, -1, 0};
    struct sembuf V1_GRUDVE_TIM1_SPACE = {GRUDVE_TIM1_SPACE, +1, 0};
    struct sembuf P1_GRUDVE_TIM2_COUNT = {GRUDVE_TIM2_COUNT, -1, 0};
    struct sembuf V1_GRUDVE_TIM2_SPACE = {GRUDVE_TIM2_SPACE, +1, 0};
    // struct sembuf P1_GRUDVE_TIM1_MUTEX = {GRUDVE_TIM1_MUTEX, -1, 0};
    // struct sembuf P1_GRUDVE_TIM2_MUTEX = {GRUDVE_TIM2_MUTEX, -1, 0};
    // struct sembuf V1_GRUDVE_TIM1_MUTEX = {GRUDVE_TIM1_MUTEX, +1, 0};
    // struct sembuf V1_GRUDVE_TIM2_MUTEX = {GRUDVE_TIM2_MUTEX, +1, 0};
    struct sembuf P1_REZULTAT_MUTEX = {REZULTAT_MUTEX, -1, 0};
    struct sembuf V1_REZULTAT_MUTEX = {REZULTAT_MUTEX, +1, 0};

    poruka.tip = SUDIJA_TIP;
    poruka.igrac_pid =getpid();
    printf("Igrac %d: Saljem prijavu.\n", getpid());
    msgsnd(msg_id, &poruka, MSG_SIZE, 0);
    msgrcv(msg_id, &poruka, MSG_SIZE, getpid(), 0);
    int tim = poruka.tim;
    //printf("Igrac %d: Moj tim je tim %d\n", getpid(), tim);
    semop(sem_id, &P1_PRIJAVLJENI_IGRACI, 1);
    srand(time(NULL)^getpid());
    while(1)
    {
        if(tim == 1) 
            semop(sem_id, &P1_GRUDVE_TIM1_COUNT, 1);
            //nepotrebni mutexi za timove
        else if(tim == 2)
            semop(sem_id, &P1_GRUDVE_TIM2_COUNT, 1);
            //nepotrebni mutexi za timove
        sleep(1);
        int pogodio = rand()%100+1;
        if(pogodio <= 20)
        {
            printf("Igrac %d: Pogodio sam.\n", getpid());
            semop(sem_id, &P1_REZULTAT_MUTEX, 1);
            rezultat[tim-1]++;
            semop(sem_id, &V1_REZULTAT_MUTEX, 1);
            poruka.tip = POMOCNIK_TIP;
            msgsnd(msg_id, &poruka, MSG_SIZE, 0);
            msgrcv(msg_id, &poruka, MSG_SIZE, getpid(), 0);
            pid_t pomocnik_pid = poruka.pomocnik_pid;
            kill(pomocnik_pid, SIGHUP);
        }
        if(tim == 1)
            semop(sem_id, &V1_GRUDVE_TIM1_SPACE, 1);
        else if(tim == 2)
            semop(sem_id, &V1_GRUDVE_TIM2_SPACE, 1);
    }
        
    return 0;
}