#ifndef SCHEDULER_H
#define SCHEDULER_H

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <string.h>

#define MAX_PROCESSES 1000
#define MAX_LINE_LENGTH 257 // 256 for the line + 1 for the null terminator

// ==========================================
// Data Structures
// ==========================================

typedef struct Process {
    char name[51];
    char description[101];
    int arrivalTime;
    int burstTime;
    int remainingTime;
    int priority;
    pid_t pid;
    int startTime;
    int endTime;
} Process;

// ==========================================
// Global Variables (Extern Declarations)
// ==========================================

extern Process processTable[MAX_PROCESSES];
extern int processCount;
extern int time;
extern volatile pid_t runningPid;

// ==========================================
// Function Declaration
// ==========================================

// Orchestration
void runCPUScheduler(char* processesCsvFilePath, int timeQuantum);

// Scheduling algorithm engines
void runFCFS(void);
void runSJF(void);
void runPriority(void);
void runRR(int timeQuantum);

// Queue sorting helpers
void sortReadyQueueByBurstTime(int* readyQueue, int readySize);
void sortReadyQueueByPriority(int* readyQueue, int readySize);

// Asynchronous handlers
void handleSignal(int signum);

// Initialization and utility functions
int parseCSV(char* processesCsvFilePath);
void resetProcessTable(void);
void createProcessPool(void);
void sortProcessesByArrivalTime(void);
void calculateAndPrintAvgWaitingTime(void);

// Output functions
void printSchedulerMode(char* mode);
void printSchedulerResults(int waitOrTurnaround, float time_val);
void printProcessExecution(int start, int end, char* processName, char* description);
void printIdleTime(int start, int end);

#endif // SCHEDULER_H