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
#define NUM_TEAS 3
#define NUM_OTHERS 6

const char *ingredients[NUM_INGREDIENTS] = {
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

// restock ingredients
void *supplier(void *arg){
    int *id_ptr = (int *)arg;
    int id = *id_ptr; // suppliers ingredient index
    unsigned int seed = time(NULL) + id;

    //forever running loop to allow all enthusiasts to finish
    while(true){
        sem_wait(&supplier_sem[id]); // sleep until an enthusiast wakes it up

        pthread_mutex_lock(&mutex); 
        printf("Supplier of %s woke up to restock\n", ingredients[id]);
        //add a random amount 1-10 pouches
        int restock_amount = (rand_r(&seed) % 10) + 1;
        pouches[id] += restock_amount;

        printf("\033[0;31mSupplier added %d %s pouches to the table (now %d)\033[0m\n", restock_amount, ingredients[id], pouches[id]);
        // wake up every enthusiast waiting on selected ingredient
        for(int i = 0; i < waiting[id]; i++){
            sem_post(&available_sem[id]);
        }
        waiting[id] = 0; // all waiters have been signaled, reset for the selected ingredient

        pthread_mutex_unlock(&mutex); // continue
    }
    return NULL;
}

void *enthusiasts(void *arg){
    int *id_ptr = (int *)arg;
    int id = *id_ptr; 
    int enthusiast_num = id + 1; // tracker for the current enthusiast

    unsigned int seed = time(NULL) + id; // random seed per thread
    int num_recipes = rand_r(&seed) %11 + 15; // now getting 15-25 recipes
    //set random pick of teas
    for(int i = 1; i <= num_recipes; i++){
        bool chosen[NUM_INGREDIENTS] = {false}; // to reset every recipe
        int num_teas = rand_r(&seed) % 2 + 1; // at least 1 at most 2
        
        //picking 1-2 unique teas
        for(int j = 0; j < num_teas; j++){
            int index;
            // ensuring they are not chosen
            do{
                index = rand_r(&seed) % NUM_TEAS;// choose one random tea
            }
            while(chosen[index]);// checks if its already picked
            chosen[index] = true; // else mark it picked
        }

        int num_others = rand_r(&seed) % 4 + 1;
        //pick 1 - 4 unique ingredients
        for(int others = 0;  others < num_others; others++){
            int oth_index;
            // keep going until we get one that is not chosen
            do{
                oth_index = rand_r(&seed) % NUM_OTHERS + NUM_TEAS;
            }
            while(chosen[oth_index]);
            chosen[oth_index] = true;
        }

        // printing recipes
        bool first_ingredient = true; // to allow for the comma to print only when necessary
        pthread_mutex_lock(&mutex); // only one thread can print its recipe line at a time
        printf("Enthusiast %d recipe %d/%d: ", enthusiast_num, i, num_recipes);

        // prints each chosen ingredient
        for(int k = 0; k < NUM_INGREDIENTS; k++){
            if(chosen[k] == true){
                if(first_ingredient == false){
                    printf(", ");
                }
                printf("%s", ingredients[k]);
                first_ingredient = false;
            }
        }
        //first unlock to allow for pouches to print
        printf("\n");
        pthread_mutex_unlock(&mutex); // allow next thread to continue

        // taking one pouch of a chosen ingredient
        for(int k = 0; k < NUM_INGREDIENTS; k++){
            if(chosen[k]){
                pthread_mutex_lock(&mutex); // to print one line at a time
                // using a while statement to allow continuous checks rather than one check when pouches is at 0
                while(pouches[k] == 0){
                    waiting[k]++; 
                    pthread_mutex_unlock(&mutex); // unlock so the supplier can go in
                    sem_post((&supplier_sem[k])); //wake up supplier
                    sem_wait((&available_sem[k])); // sleep until restocked
                    pthread_mutex_lock(&mutex); // lock again to continue;
                }
                pouches[k]--; // decrement remaining pouches
                printf("Enthusiast %d took %s (%d left)\n", enthusiast_num, ingredients[k], pouches[k]);
                pthread_mutex_unlock(&mutex);
            }
        }
        pthread_mutex_lock(&mutex);
        printf("\033[0;92mEnthusiast %d prepared tea %d/%d\033[0m\n", enthusiast_num, i, num_recipes);
        pthread_mutex_unlock(&mutex);
        //wait a random amount of time to drink the tea
        usleep(rand_r(&seed) % 5000);
    }
    return NULL;
}


int main(void){
    printf("CS 370 Project 5 - Tea Enthusiast Problem - Solved by Jesse Arias\n\n");

    pthread_mutex_init(&mutex, NULL);
    for(int i = 0; i < NUM_INGREDIENTS; i++){
        pouches[i] = INITIAL_POUCHES;
        waiting[i] = 0;
        sem_init(&supplier_sem[i], 0, 0); //suppliers start asleep
        sem_init(&available_sem[i], 0, 0); // nobody gets awoken yet
        printf("Supplier of %s initialized with %d pouches\n", ingredients[i], INITIAL_POUCHES);
    }
    
    printf("\n"); // to have space between supplier output and enthusiasts output

    //created two arrays to hold one spot for each supplier
    // SUPPLIERS
    int suppliers_id[NUM_SUPPLIERS]; 
    pthread_t supplier_threads[NUM_SUPPLIERS];

    // looping through each created supplier
    for(int i = 0; i < NUM_SUPPLIERS; i++){
        suppliers_id[i] = i;
        // error checking exit if creation fails
        if(pthread_create(&supplier_threads[i], NULL, supplier, &suppliers_id[i]) != 0){
            perror("pthread_create");
            exit(1);
        }
    }

    // ENTHUSIASTS
    int enthusiast_id[NUM_ENTHUSIASTS];
    pthread_t enthusiast_threads[NUM_ENTHUSIASTS];

    for(int i = 0; i < NUM_ENTHUSIASTS; i++){
        enthusiast_id[i] = i;
        //error checking exit if creation fails
        if(pthread_create(&enthusiast_threads[i], NULL, enthusiasts, &enthusiast_id[i]) != 0){
            perror("pthread_create");
            exit(1);
        }
    }

    for(int i = 0; i < NUM_ENTHUSIASTS; i++){
        pthread_join(enthusiast_threads[i], NULL);
        if(i == NUM_ENTHUSIASTS - 1){
            printf("All enthusiasts done.\n");
        }
    }

    return 0;
}

