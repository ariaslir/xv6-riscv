#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <stdbool.h>
#include <errno.h>

//defining constants for easier readability
#define NUM_INGREDIENTS 9 
#define NUM_SUPPLIERS 9
#define NUM_ENTHUSIASTS 18
#define INITIAL_POUCHES 4

const char *ingredients[9] = {
    "white leaf",
    "green leaf", 
    "oolong tea leaf",
    "chamomile tea", 
    "peppermint oil", 
    "hibiscus leaves",
    "puffed rice",
    "spice",
    "dried berries"
};



int pouches[NUM_INGREDIENTS]; // number of ingrediants
pthread_mutex_t mutex; // mutex: guards pouch
sem_t supplier_sem[NUM_INGREDIENTS]; // wakes supplier i 
sem_t available_sem[NUM_INGREDIENTS]; // wake waiting enthusiasts
int waiting[NUM_INGREDIENTS]; // number of enthusiasts waiting on i 


int main(void){
    printf("CS 370 Project 5 - Tea Enthusiast Problem - Solved by Jesse Arias\n");

    pthread_mutex_init(&mutex, NULL);
    for(int i = 0; i < NUM_INGREDIENTS; i++){
        pouches[i] = INITIAL_POUCHES;
        waiting[i] = 0;
        sem_init(&supplier_sem[i], 0, 0); //suppliers start asleep
        sem_init(&available_sem[i], 0, 0); // nobody gets awoken yet
    }

    // just to ensure the access was correct and can print out the names
    for(int i = 0; i < 9; i++){
        printf("Ingredient name: %s\n", ingredients[i]);
    }
    return 0;
}






