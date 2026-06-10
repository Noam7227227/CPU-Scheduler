#include "scheduler.h"

// Global variables
Process processTable[MAX_PROCESSES];
int processCount = 0; // How many processes we actually have
int time = 0; // Global time variable to track the current time in the scheduler
volatile pid_t runningPid = -1; // Bridge variable between the parent loop and the asynchronous handler

/**
 * Orchestrates the execution of all CPU scheduling algorithms.
 * Parses the input CSV, orders the processes by arrival time, and runs each 
 * scheduler sequentially (FCFS, SJF, Priority, Round Robin).
 * The process pool and tracking table are cleanly reset between each run 
 * to ensure an isolated simulation environment for the next algorithm.
 */
void runCPUScheduler(char* processesCsvFilePath, int timeQuantum) {   
    if (parseCSV(processesCsvFilePath) < 0) {
        fprintf(stderr, "Failed to parse processes from CSV file.\n");
        return;
    }
    // Baseline requirement: All engines assume the initial queue is sorted chronologically
    sortProcessesByArrivalTime();

    createProcessPool();
    runFCFS();
    resetProcessTable(); 

    createProcessPool();
    runSJF();
    resetProcessTable();

    createProcessPool();
    runPriority();
    resetProcessTable();

    createProcessPool();
    runRR(timeQuantum);
}

/**
 * Executes the First-Come, First-Served (FCFS) scheduling algorithm.
 * Since the process table is pre-sorted by arrival time, this engine iterates 
 * sequentially. FCFS is non-preemptive, meaning each process runs to completion 
 * (burst time) before the CPU considers the next process. If the CPU is ready 
 * but the next process hasn't arrived, the system idles.
 */
void runFCFS() {
    printSchedulerMode("FCFS");

    for(int i = 0; i < processCount; i++) {
        // Fast-forward global time if the CPU is idling waiting for the next arrival
        int timing = time;
        while (time < processTable[i].arrivalTime) {
            time++;
        }

        if (timing < time) {
            printIdleTime(timing, time); 
        }

        processTable[i].startTime = time;
        printProcessExecution(time, time + processTable[i].burstTime, processTable[i].name, processTable[i].description);

        // Wake the child process and wait for synchronous completion (non-preemptive)
        kill(processTable[i].pid, SIGCONT);
        waitpid(processTable[i].pid, NULL, 0);

        time += processTable[i].burstTime;
        processTable[i].endTime = time;
    }
    calculateAndPrintAvgWaitingTime();
}

/**
 * Executes the Shortest Job First (SJF) scheduling algorithm.
 * This implementation is non-preemptive. Once a process is selected based on 
 * its shortest burst time, it runs to completion. The ready queue is dynamically 
 * built as processes arrive and sorted before each dispatch.
 */
void runSJF() {
    printSchedulerMode("SJF");

    int readyQueue[MAX_PROCESSES];
    int readySize = 0;
    int queued[MAX_PROCESSES] = {0}; 
    int compleatedProcesses = 0;

    while (compleatedProcesses < processCount) {
        // Check for newly arrived processes and add them to the ready queue
        for (int i = 0; i < processCount; i++) {
            if (processTable[i].arrivalTime <= time && !queued[i]) {
                readyQueue[readySize++] = i;
                queued[i] = 1; 
            }
        }

        // If the ready queue is empty, fast-forward time to the next closest arrival
        if (readySize == 0) {
            int nextArrival = -1;
            for (int i = 0; i < processCount; i++) {
                if (!queued[i]) {
                    // Because processes are pre-sorted by arrival, the first unqueued is the earliest
                    nextArrival = processTable[i].arrivalTime;
                    break; 
                }
            }
            
            if (nextArrival != -1) {
                printIdleTime(time, nextArrival);
                time = nextArrival; 
            }
            continue; 
        }

        sortReadyQueueByBurstTime(readyQueue, readySize);
        int idx = readyQueue[0];

        processTable[idx].startTime = time;
        printProcessExecution(time, time + processTable[idx].burstTime, processTable[idx].name, processTable[idx].description);

        // Wake the child process and wait for synchronous completion (non-preemptive)
        kill(processTable[idx].pid, SIGCONT);
        waitpid(processTable[idx].pid, NULL, 0);

        time += processTable[idx].burstTime;
        processTable[idx].endTime = time;

        // Dequeue completed process by shifting the array left
        for (int j = 1; j < readySize; j++) {
            readyQueue[j - 1] = readyQueue[j];
        }
        readySize--;
        compleatedProcesses++;
    }
    calculateAndPrintAvgWaitingTime();
}

/**
 * Executes the Priority scheduling algorithm.
 * This implementation is non-preemptive. The process with the highest priority 
 * (determined by the sorting logic) is selected from the ready queue and runs 
 * to completion. The ready queue is dynamically updated as new processes arrive.
 */
void runPriority() {
    printSchedulerMode("Priority");

    int readyQueue[MAX_PROCESSES];
    int readySize = 0;
    int queued[MAX_PROCESSES] = {0}; 
    int compleatedProcesses = 0;

    while (compleatedProcesses < processCount) {
        // Check for newly arrived processes and add them to the ready queue
        for (int i = 0; i < processCount; i++) {
            if (processTable[i].arrivalTime <= time && !queued[i]) {
                readyQueue[readySize++] = i;
                queued[i] = 1; 
            }
        }

        // If the ready queue is empty, fast-forward time to the next closest arrival
        if (readySize == 0) {
            int nextArrival = -1;
            for (int i = 0; i < processCount; i++) {
                if (!queued[i]) {
                    // Because processes are pre-sorted by arrival, the first unqueued is the earliest
                    nextArrival = processTable[i].arrivalTime;
                    break; 
                }
            }
            
            if (nextArrival != -1) {
                printIdleTime(time, nextArrival);
                time = nextArrival; 
            }
            continue; 
        }
        sortReadyQueueByPriority(readyQueue, readySize);
        int idx = readyQueue[0];

        processTable[idx].startTime = time;
        printProcessExecution(time, time + processTable[idx].burstTime, processTable[idx].name, processTable[idx].description);

        // Wake the child process and wait for synchronous completion (non-preemptive)
        kill(processTable[idx].pid, SIGCONT);
        waitpid(processTable[idx].pid, NULL, 0);

        time += processTable[idx].burstTime;
        processTable[idx].endTime = time;

        // Dequeue completed process by shifting the array left
        for (int j = 1; j < readySize; j++) {
            readyQueue[j - 1] = readyQueue[j];
        }
        readySize--;
        compleatedProcesses++;
    }
    calculateAndPrintAvgWaitingTime();
}

/**
 * Executes the Round Robin (RR) scheduling algorithm.
 * This is a preemptive scheduler. Processes are given a fixed time quantum.
 * If a process does not finish within its quantum, it is interrupted via SIGALRM, 
 * suspended (SIGSTOP), and moved to the back of the ready queue.
 * Asynchronous signal handlers are used, necessitating sigprocmask blocks 
 * to protect queue modifications from race conditions.
 */
void runRR( int timeQuantum) {
    printSchedulerMode("Round Robin");

    int readyQueue[MAX_PROCESSES];
    int readySize = 0;
    int queued[MAX_PROCESSES] = {0}; 
    int compleatedProcesses = 0;

    // Register async handlers for preemption (SIGALRM) and manual termination (SIGINT)
    struct sigaction sa;
    sa.sa_handler = handleSignal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; 
    if (sigaction(SIGALRM, &sa, NULL) < 0 || sigaction(SIGINT, &sa, NULL) < 0) {
        perror("Sigaction setup failed");
        exit(EXIT_FAILURE);
    }

    sigset_t blockMask, oldMask;
    sigemptyset(&blockMask);
    sigaddset(&blockMask, SIGALRM);

    while (compleatedProcesses < processCount) {
        // Critical Section: Protect queue modifications from async signal handlers
        sigprocmask(SIG_BLOCK, &blockMask, &oldMask);

        // Check for newly arrived processes
        for (int i = 0; i < processCount ; i++) {
            if (processTable[i].arrivalTime <= time && !queued[i]) {
                readyQueue[readySize++] = i;
                queued[i] = 1; 
            }
        }

        // Fast-forward time if the CPU is idling waiting for the next arrival
        if (readySize == 0) {
            int nextArrivel = -1;
            for (int i = 0; i < processCount ; i++) {
                if (!queued[i]) {
                    
                    nextArrivel = processTable[i].arrivalTime;
                    break;
                }
            }
            if (nextArrivel != -1) {
                printIdleTime(time, nextArrivel);
                time = nextArrivel;
            }
            sigprocmask(SIG_SETMASK, &oldMask, NULL);
            continue;
        }

        int idx = readyQueue[0];
        runningPid = processTable[idx].pid;

        if (processTable[idx].startTime == -1) {
            processTable[idx].startTime = time;
        }
        
        // End critical section: safe to allow alarms again
        sigprocmask(SIG_SETMASK, &oldMask, NULL);

        // Case 1: Process will finish within the time quantum
        if (processTable[idx].remainingTime <= timeQuantum) {
            int runTime = processTable[idx].remainingTime;
            printProcessExecution(time, time + runTime, processTable[idx].name, processTable[idx].description);

            // Cancel any pending hardware alarms to prevent interrupting a clean exit
            alarm(0);
            kill(runningPid, SIGCONT);

            int status;
            waitpid(runningPid, &status, 0);

            time += runTime;
            processTable[idx].remainingTime = 0;
            processTable[idx].endTime = time;
            compleatedProcesses++;

            // Guard queue modification: dequeue completed process
            sigprocmask(SIG_BLOCK, &blockMask, &oldMask);
            for (int j = 1; j < readySize ; j++) {
                readyQueue[j - 1] = readyQueue[j];
            }
            readySize--;
            runningPid = -1;
            sigprocmask(SIG_SETMASK, &oldMask, NULL);
        } else {
            // Case 2: Process will be preempted by the time quantum
            printProcessExecution(time, time + timeQuantum, processTable[idx].name, processTable[idx].description);

            alarm(timeQuantum);
            kill(runningPid, SIGCONT);

            // Wait for child to be suspended (WUNTRACED catches SIGSTOP from handleSignal)
            int status;
            waitpid(runningPid, &status, WUNTRACED);

            time += timeQuantum;
            processTable[idx].remainingTime -= timeQuantum;

            // Guard queue modification: re-queue preempted process
            sigprocmask(SIG_BLOCK, &blockMask, &oldMask);

            // Enqueue any processes that arrived during this execution window first
            for (int i = 0; i < processCount; i++) {
                if (processTable[i].arrivalTime <= time && !queued[i]) {
                    readyQueue[readySize++] = i;
                    queued[i] = 1;
                }
            }
            // Cycle the preempted process to the back of the queue
            int currentHead = readyQueue[0];
            for (int j = 1; j < readySize; j++) {
                readyQueue[j - 1] = readyQueue[j];
            }
            readyQueue[readySize - 1] = currentHead;
            
            runningPid = -1; 
            sigprocmask(SIG_SETMASK, &oldMask, NULL);
        }
    }
    printSchedulerResults(1, (float)time);
}

/**
 * Asynchronous signal handler for the scheduler.
 * Handles SIGALRM: Suspends the currently active process when its time quantum expires.
 * Handles SIGINT (Ctrl+C): Ensures graceful shutdown by killing any active 
 * child process before terminating the parent scheduler to prevent orphaned processes.
 */
void handleSignal(int signum) {
    if (runningPid > 0) {
        if (signum == SIGALRM) {
            kill(runningPid, SIGSTOP);
        } else if (signum == SIGINT) {
            kill(runningPid, SIGKILL);
            exit(EXIT_FAILURE);
        }
    } else {
        if (signum == SIGINT) {
            exit(EXIT_FAILURE);
        }
    }
}
