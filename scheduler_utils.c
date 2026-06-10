#include "scheduler.h"

// ==========================================
// Output Functions
// ==========================================

void printSchedulerMode(char* mode) {
    char buffer[512];
    int length = snprintf(buffer, sizeof(buffer),
        "══════════════════════════════════════════════\n"
        ">> Scheduler Mode : %s\n"
        ">> Engine Status  : Initialized\n"
        "──────────────────────────────────────────────\n\n", mode);

    write(STDOUT_FILENO, buffer, length);
}

void printSchedulerResults(int waitOrTurnaround, float time) {
    char buffer[512];
    int length;

    if (waitOrTurnaround == 0) {
        length = snprintf(buffer, sizeof(buffer),
            "\n──────────────────────────────────────────────\n"
            ">> Engine Status  : Completed\n"
            ">> Summary        :\n"
            "   └─ Average Waiting Time : %.2f time units\n"
            ">> End of Report\n"
            "══════════════════════════════════════════════\n\n", time);
    } else {
        length = snprintf(buffer, sizeof(buffer),
            "\n──────────────────────────────────────────────\n"
            ">> Engine Status  : Completed\n"
            ">> Summary        :\n"
            "   └─ Total Turnaround Time : %.0f time units\n"
            ">> End of Report\n"
            "══════════════════════════════════════════════\n\n", time);
    }

    write(STDOUT_FILENO, buffer, length);
}

void printProcessExecution(int start, int end, char* processName, char* description) {
    char buffer[256];
    int length = snprintf(buffer, sizeof(buffer), "%d → %d: %s Running %s.\n", 
                          start, end, processName, description);
    
    write(STDOUT_FILENO, buffer, length);
}

void printIdleTime(int start, int end) {
    char buffer[64];
    int length = snprintf(buffer, sizeof(buffer), "%d → %d: Idle.\n", start, end);
    
    write(STDOUT_FILENO, buffer, length);
}
// ==========================================
// Initialization and Utility Functions
// ==========================================

/**
 * Parses process data from a CSV file into the global process table.
 */
int parseCSV(char* processesCsvFilePath){
    FILE* file = fopen(processesCsvFilePath, "r");
    if (file == NULL) {
        perror("Error opening file");
        return -1;
    }
    char line[MAX_LINE_LENGTH];
    int count = 0;
    while (fgets(line, sizeof(line), file) != NULL && count < MAX_PROCESSES) {
        line[strcspn(line, "\n")] = '\0';
        
        char* token = strtok(line, ",");
        if (token == NULL) continue;
        strncpy(processTable[count].name, token, 50);
        processTable[count].name[50] = '\0';

        token = strtok(NULL, ",");
        if (token == NULL) continue;
        strncpy(processTable[count].description, token, 100);
        processTable[count].description[100] = '\0';

        token = strtok(NULL, ",");
        if (token == NULL) continue;
        processTable[count].arrivalTime = atoi(token);

        token = strtok(NULL, ",");
        if (token == NULL) continue;
        processTable[count].burstTime = atoi(token);

        token = strtok(NULL, ",");
        if (token == NULL) continue;
        processTable[count].priority = atoi(token);

        processTable[count].remainingTime = processTable[count].burstTime; 
        processTable[count].pid = -1; 
        processTable[count].startTime = -1; 
        processTable[count].endTime = -1;
        
        count++;
    }
    fclose(file);
    processCount = count;
    return count;
}

/**
 * Resets process metrics to prepare for the next scheduling algorithm.
 */
void resetProcessTable() {
    time = 0;
    for (int i = 0; i < processCount; i++) {
        processTable[i].remainingTime = processTable[i].burstTime;
        processTable[i].pid = -1;
        processTable[i].startTime = -1;
        processTable[i].endTime = -1;
    }
}

/**
 * Forks child processes for the scheduler to manage. 
 * Children immediately suspend themselves (SIGSTOP) and wait for the 
 * scheduler to send SIGCONT.
 */
void createProcessPool() {
    for (int i = 0; i < processCount; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("Error creating process");
            exit(EXIT_FAILURE);
        } else if (pid == 0) {
            raise(SIGSTOP); 
            
            unsigned int timeToRun = processTable[i].remainingTime;

            alarm(timeToRun);
            pause();

            exit(EXIT_SUCCESS);
        } else {
            processTable[i].pid = pid;
            int status;
            waitpid(pid, &status, WUNTRACED);
        }
    }
}

/**
 * Sorts the global process table by arrival time using a stable bubble sort.
 */
void sortProcessesByArrivalTime() {
    for (int i = 0; i < processCount - 1; i++) {
        for (int j = 0; j < processCount - i - 1; j++) {
            if (processTable[j].arrivalTime > processTable[j + 1].arrivalTime) {
                Process temp = processTable[j];
                processTable[j] = processTable[j + 1];
                processTable[j + 1] = temp;
            }
        }
    }
}


/**
 * Sorts the ready queue based on process priority.
 * Uses a stable Bubble Sort. Tie-breaking rule: If both priorities are equal, 
 * the process that appeared first in the input file (lower index) gets priority.
 */
void sortReadyQueueByPriority(int* readyQueue, int readySize) {
    for (int i = 0; i < readySize - 1; i++) {
        for (int j = 0; j < readySize - i - 1; j++) {
            int idxA = readyQueue[j];
            int idxB = readyQueue[j + 1];

            if (processTable[idxA].priority > processTable[idxB].priority || 
                (processTable[idxA].priority == processTable[idxB].priority && idxA > idxB)) {
                    int temp = readyQueue[j];
                    readyQueue[j] = readyQueue[j + 1];
                    readyQueue[j + 1] = temp;
            }
        }
    }
}

/**
 * Sorts the ready queue based on process burst time (shortest first).
 * Uses a stable Bubble Sort. Tie-breaking rule: If burst times are equal, 
 * the process that appeared first in the input file (lower index) gets priority.
 */
void sortReadyQueueByBurstTime(int* readyQueue, int readySize) {
    for (int i = 0; i < readySize - 1; i++) {
        for (int j = 0; j < readySize - i - 1; j++) {
            int idxA = readyQueue[j];
            int idxB = readyQueue[j + 1];

            if (processTable[idxA].burstTime > processTable[idxB].burstTime || 
                (processTable[idxA].burstTime == processTable[idxB].burstTime && idxA > idxB)) {
                    int temp = readyQueue[j];
                    readyQueue[j] = readyQueue[j + 1];
                    readyQueue[j + 1] = temp;
                }
        }
    }
}

/**
 * Calculates and prints the average waiting time for all processes.
 */
void calculateAndPrintAvgWaitingTime(){
    int totalWaitingTime = 0;
    for (int i = 0; i < processCount; i++) {
        int waitingTime = processTable[i].startTime - processTable[i].arrivalTime;
        totalWaitingTime += waitingTime;
    }
    float averageWaitingTime = (float)totalWaitingTime / processCount;
    printSchedulerResults(0, averageWaitingTime);   
}
