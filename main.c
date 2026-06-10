#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scheduler.h"

int main(int argc, char *argv[]) {
    if (argc != 4) {
        printf("Usage: %s <CPU-Schedule> <Processes.csv> <Time-Quantum>",
               argv[0]);
        exit(0);
    }

    if (strcmp(argv[1], "CPU-Scheduler") == 0) {
        char *processesCsvFilePath = argv[2];
        int timeQuantum = atoi(argv[3]);
        runCPUScheduler(processesCsvFilePath, timeQuantum);
    }
}