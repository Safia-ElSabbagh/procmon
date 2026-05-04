//Name: Safia Mohamed
//ID: 20231088
//Part 3
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <termios.h>
#include <fcntl.h>

//Colors for prining
#define GRN   "\x1B[32m"
#define YEL   "\x1B[33m"
#define BLU   "\x1B[34m"
#define CYAN   "\x1B[36m"
#define RESET "\x1B[0m"


void memory(){
    FILE *fptr;
    fptr = fopen("/proc/meminfo", "r");

    long totalValue;
    long availableValue;

    char line[256];
    char *totalMem = "MemTotal:";
    char *availableMem = "MemAvailable:";

    int found = 0;
    
    if(fptr == NULL){
        printf("ERROR: coudln't open file");
        return;
    }

    //loop untill finding both total and availablr memory
    while(found != 2){
        //break if no more lines to read
        if(!fgets(line, sizeof(line), fptr))
            break;
        
        if(strstr(line, totalMem)){
           sscanf(line, "MemTotal: %ld kB", &totalValue);
           found++;
        }
        else if(strstr(line, availableMem)){
            sscanf(line, "MemAvailable: %ld kB", &availableValue);
            found++;
        }
        
    }

    //caculate used memory and then the % it takes
    long usedMem = totalValue - availableValue;
    double precentage = ((double)usedMem / (double)totalValue) * 100;
    int filled = (precentage / 100) * 20;

    printf(GRN "MEM   " RESET "[");
    for(int i = 0; i < filled; i++){
        printf("#");
    }
    for(int i = 0; i < 20 - filled; i++){
        printf("-");
    }
    printf("]  %.2lf%%  ", precentage);
    printf("(%ld / %ld) MB\n", usedMem/1024, totalValue/1024);

    fclose(fptr);
}


void uptime(){
    FILE *fptr;
    fptr = fopen("/proc/uptime", "r");//this file has the uptime and cummulative idle time

    if(fptr == NULL){
        printf("ERROR: coudln't open file");
        return;
    }

    double time;
    //get the uptime time for file
    fscanf(fptr,"%lf", &time);

    printf(GRN "UPTIME:   " RESET "%ld sec\n\n", (long)time);//print the integer part bs

    fclose(fptr);
}

void procCount(){
    int numProc = 0;
    //opne proc dir
    DIR *dir = opendir("/proc");

    if(dir == NULL){
        perror("ERROR: couldn't open Dir");
        return;
    } 

    struct dirent *file;
    //read each file name in this dir
    while((file = readdir(dir)) != NULL){

        //check if the filename is a number (proccess file)
        if(atoi(file->d_name) > 0){
            numProc++;
        }
    }

    printf("%-8s %-20d\n", GRN "PROC" RESET, numProc);


}

void proccesses(){
    int numProc = 0;
    DIR *dir = opendir("/proc");

    if(dir == NULL){
        perror("ERROR: couldn't open Dir");
        return;
    } 
    printf(CYAN "%-8s %-20s\n" RESET, "PID", "NAME");
    printf("________ ____________________\n");

    struct dirent *file;
    while((file = readdir(dir)) != NULL){

        //check if the string is a number (proccess file)
        if(atoi(file->d_name) > 0){
            numProc++;
            char path[512];
            //for each proccess go inside it's dir to access the comm file
            snprintf(path, sizeof(path), "/proc/%s/comm", file->d_name);

            //for each proccess open it's comm file
            FILE *fptr;
            fptr = fopen(path, "r");
            char line[256];

            if(fptr == NULL){
                perror("ERROR: coudln't open file");
                continue;
            }

            //display only 15 proccesses
            if(numProc > 15) break;
            
            //get proccess name
            fgets(line, sizeof(line), fptr);
            //remove extra \n at the end of the file
            line[strcspn(line, "\n")] = 0;
            printf("%-8s %-20s\n", file->d_name, line);
            fclose(fptr);

        }
    }
    closedir(dir);

}

//struct for the 7 CPU stats
struct cpu_stat {
    long user, nice, system, idle, iowait, irq, softirq;
};

void cpuStatRead (struct cpu_stat *stat){
    FILE *fptr;
    fptr = fopen("/proc/stat", "r");

    if(fptr == NULL){
        perror("ERROR: coudln't open file");
        return;
    }
    
    //we already know the format so no need for loops
    fscanf(fptr, "cpu %ld %ld %ld %ld %ld %ld %ld", 
       &stat->user, &stat->nice, &stat->system, &stat->idle, &stat->iowait, &stat->irq, &stat->softirq);
    
    fclose(fptr);
}

void cpuStatDisplay(struct cpu_stat *curr, struct cpu_stat *prev){
    long delta_user = curr->user - prev->user;
    long delta_nice = curr->nice - prev->nice;
    long delta_sys = curr->system - prev->system;
    long delta_idle = curr->idle - prev->idle;
    long delta_iowait = curr->iowait - prev->iowait;
    long delta_irq = curr->irq - prev->irq;
    long delta_softirq = curr->softirq - prev->softirq;

    long total_delta = delta_user + delta_sys + delta_nice + delta_idle 
                    + delta_iowait + delta_irq + delta_softirq;

    if(total_delta == 0) {
        printf(GRN "CPU   " RESET "[--------------------]  0.00%%\n");
        return;
    }

    double cpuUsage = (((double)total_delta - (double)delta_idle) / total_delta)*100;

    int filled = (cpuUsage / 100) * 20;

    printf(GRN "CPU   " RESET"[");
    for(int i = 0; i < filled; i++){
        printf("#");
    }
    for(int i = 0; i < 20 - filled; i++){
        printf("-");
    }
    printf("]  %.2lf%%\n", cpuUsage);
}


int main() {
    //make stdin non-blocking
    fcntl(STDIN_FILENO, F_SETFL, O_NONBLOCK);

    struct cpu_stat curr;
    struct cpu_stat prev;
    cpuStatRead(&prev);  //first cpu read

    while(true){
        printf(BLU "Mini-HTOP V2 Pro\n" RESET);
        printf("Press " YEL "q" RESET " to quit\n\n"); 
    
        char c;
        //read if an input entered and = q break else it return -1 and loop continue
        if(read(STDIN_FILENO, &c, 1) == 1 && c == 'q') break;
    
        cpuStatRead(&curr);  //second read after 1 sec
        memory();   //memory display
        cpuStatDisplay(&curr, &prev);   //cpu display
        procCount();
        uptime();
        proccesses();
        sleep(1);
        prev = curr;
        
        // system("clear");
        //clearing qemu terminal clear doesn't work with it
        printf("\033[H\033[2J");
        fflush(stdout);
        
    }

    return 0;
}