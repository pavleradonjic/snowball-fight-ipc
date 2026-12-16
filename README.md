# snowball-fight-ipc

Multi-process snowball fight simulation in C using System V IPC: semaphores, message queues, shared memory and signals.

Two teams of three players throw snowballs at each other. Each team starts with a pile of 30 snowballs, every throw has a 20% chance to hit, and the team with more hits at the end wins. Every participant is a separate Linux process, and all coordination happens through IPC objects.

Written for the Operating Systems 1 course (Faculty of Science, University of Kragujevac).

## How it works

There are three kinds of processes:

| Process | Count | Role |
|---|---|---|
| Player (`igrac`) | 6 | Takes a snowball, throws it, records hits |
| Referee (`sudija`) | 1 | Registers players, assigns teams, starts the match, announces the result |
| Assistant | 1 | Created by the referee with `fork()`, prints the current score |

Match flow:

1. The referee starts and creates the assistant with `fork()`.
2. Each player sends a registration message to the referee through a message queue.
3. The referee puts the first three players in team 1 and the next three in team 2. Its reply contains the player's team and the assistant's PID.
4. Once all six players are registered, the referee releases the snowball piles (30 per team) and the match begins.
5. A player waits for a snowball from its team's pile, sleeps for one second, then throws. On a hit (20% chance) the player increments its team's score in shared memory and sends `SIGHUP` to the assistant.
6. The assistant prints the current score every time it receives `SIGHUP`.
7. After each throw the player signals that the snowball is used up. When both piles are used up, the referee prints the final score and the winner (or a draw).

## IPC mechanisms used

| Mechanism | Used for |
|---|---|
| Message queue | Player registration and team assignment |
| Semaphores | Snowball piles, start of the match, mutual exclusion for the score, end of match detection |
| Shared memory | The score of both teams |
| Signals (`SIGHUP`) | Player notifies the assistant that the score changed |
| `fork()` | Referee creates the assistant |

## Design notes

- **The player updates the score, not the assistant.** Standard signals are not queued: if two `SIGHUP` signals arrive close together, the assistant may see only one of them. If the assistant counted hits in its signal handler, some hits would be lost. Here the signal is only a notification, and the actual count lives in shared memory, protected by a semaphore.
- **The assistant's PID is sent in the registration reply.** Players do not need to ask for it on every hit, which saves messages and IPC resources.
- **The "snowball used" semaphore is released after the hit is recorded.** This guarantees the referee never reads the score before the last throw is fully counted.

## Build

```bash
gcc -o init init.c
gcc -o sudija sudija.c
gcc -o igrac igrac.c
```

## Run

All programs derive their IPC key with `ftok("./init.c", 1)`, so they must be started from the directory that contains `init.c`.

```bash
./init        # creates and initializes the IPC objects (once)
./sudija      # start the referee (it also creates the assistant)
./igrac       # start this in 6 separate terminals
```

Program output is in Serbian (without diacritics), for example:

```
Igrac 4102: Saljem prijavu.
Sudija: Prijavio sam igraca 4102 u tim 1.
Igrac 4105: Pogodio sam protivnika.
Pomocnik: Trenutni rezultat je 1-0.
Sudija: Konacni rezultat je 11-9. Pobedio je Tim 1.
```

## Cleanup

If a run is interrupted, remove the leftover IPC objects:

```bash
ipcs                    # list message queues, semaphores, shared memory
ipcrm -a                # remove all IPC objects owned by the current user
```

## Notes

- The referee runs matches in a loop: after announcing the result it resets the score and registers six new players for the next match.
- Tested on Linux.
