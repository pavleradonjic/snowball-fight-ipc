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

    struct sembuf V6_PRIJAVLJENI_IGRACI = {PRIJAVLJENI_IGRACI, +6, 0};
    struct sembuf V30_GRUDVE_TIM1_COUNT = {GRUDVE_TIM1_COUNT, +30, 0};
    struct sembuf V30_GRUDVE_TIM2_COUNT = {GRUDVE_TIM2_COUNT, +30, 0};
    struct sembuf P30_GRUDVE_TIM1_SPACE = {GRUDVE_TIM1_SPACE, -30, 0};
    struct sembuf P30_GRUDVE_TIM2_SPACE = {GRUDVE_TIM2_SPACE, -30, 0};
    struct sembuf P1_REZULTAT_MUTEX = {REZULTAT_MUTEX, -1, 0};
    struct sembuf V1_REZULTAT_MUTEX = {REZULTAT_MUTEX, +1, 0};

//int tim;
int sem_id;
int *rezultat;

void handler(int sig)
{
    //pogresno sam shvatio tekst zadatka, mislio sam da pomocnik treba da menja
    //rezultat, medjutim to radi sam igrac kada pogodi, gde sam funkcionalnsst
    //koja je bila podesena na handler samo premestio u telo if-a
    //kada igrac pogodi
    semop(sem_id, &P1_REZULTAT_MUTEX, 1);
    printf("POMOCNIK:Trenutni rezultat je %d-%d.\n", rezultat[0], rezultat[1]);
    semop(sem_id, &V1_REZULTAT_MUTEX, 1);
}

#define MSG_SIZE sizeof(poruka)-sizeof(long)

int main()
{
    key_t key = ftok("./init.c", 1);
    int shm_id = shmget(key, 2 * sizeof(int), IPC_CREAT|0666);
    rezultat = (int *)shmat(shm_id, NULL, 0);
    //rezultat[0] = 0;  //ostao prekopiran deo koda iz fajla init.c, 
    //rezultat[0] = 1;  //pa je rezultat uvek stavljan na 0:1
    int msg_id = msgget(key, IPC_CREAT|0666);
    sem_id = semget(key, 8, IPC_CREAT|0666);

    Poruka poruka;
    
    signal(SIGHUP, handler);

    pid_t pid1 = fork();
    if(pid1 == 0)
    {
        while(1)    //znam da je glavni sudija mogao preko forka da posalje pid 
        {           //pomocnika, ali se nisam setio pa sam uradio na ovaj nacin
            msgrcv(msg_id, &poruka, MSG_SIZE, POMOCNIK_TIP, 0);
            poruka.tip = poruka.igrac_pid;
            //tim = poruka.tim;
            poruka.pomocnik_pid = getpid();
            msgsnd(msg_id, &poruka, MSG_SIZE, 0);
        }
    }
    else
    {   
        while(1)
        {
            for(int i=0; i<3; i++)
            {
                msgrcv(msg_id, &poruka, MSG_SIZE, SUDIJA_TIP, 0);
                printf("Sudija: Prijavio sam igraca %d u tim 1.\n", poruka.igrac_pid);
                poruka.tim = 1;
                poruka.tip = poruka.igrac_pid;
                msgsnd(msg_id, &poruka, MSG_SIZE, 0);
            }
            for(int i=0; i<3; i++)
            {
                msgrcv(msg_id, &poruka, MSG_SIZE, SUDIJA_TIP, 0);
                printf("Sudija: Prijavio sam igraca %d u tim 2.\n", poruka.igrac_pid);
                poruka.tim = 2;
                poruka.tip = poruka.igrac_pid;
                msgsnd(msg_id, &poruka, MSG_SIZE, 0);
            }
            //semop(sem_id, )
            semop(sem_id, &V30_GRUDVE_TIM1_COUNT, 1);
            semop(sem_id, &V30_GRUDVE_TIM2_COUNT, 1);
            semop(sem_id, &V6_PRIJAVLJENI_IGRACI, 1);

            semop(sem_id, &P30_GRUDVE_TIM1_SPACE, 1);
            semop(sem_id, &P30_GRUDVE_TIM2_SPACE, 1);

            semop(sem_id, &P1_REZULTAT_MUTEX, 1);
            int pobednik = rezultat[0]>rezultat[1]?1:(rezultat[1]==rezultat[0]?0:2);
            if(pobednik != 0)
                printf("Sudija: Rezultat je %d-%d. Pobedio je Tim %d.\n",rezultat[0], rezultat[1], pobednik);
            else
                printf("Sudija: Nereseno je. Rezultat %d-%d.\n",rezultat[0], rezultat[1]);
            semop(sem_id, &V1_REZULTAT_MUTEX, 1);
            //za nprimanje novih igraca za sledeu partiju je samo 
            //falilo anuliranje rezultata
            rezultat[0] = rezultat[1] = 0;
        }
    }
}