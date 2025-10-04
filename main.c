#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define N 5     // Number of Philosophers
#define MAX_MEALS_IN_ROW 2
#define TOTAL_MEALS 20

typedef struct SharedData
{
    int meals_eaten[N];
    pthread_mutex_t forks[N];
    pthread_mutex_t meal_mutex;
    int total_meals;
} SharedData;

typedef struct ThreadArg
{
    SharedData *data;
    int id;
} ThreadArg;

void random_sleep(int max_seconds)
{
    usleep((rand() % max_seconds + 1) * 500000);
}

int check_quota(SharedData *data, int id)
{
    int skip = 0;
    pthread_mutex_lock(&data->meal_mutex);
    if (data->meals_eaten[id] >= MAX_MEALS_IN_ROW)
    {
        data->meals_eaten[id] = 0;
        skip = 1;
    }

    pthread_mutex_unlock(&data->meal_mutex);
    return skip;
}

void *philosopher(void *arg)
{
    ThreadArg *thread_arg = (ThreadArg *)arg;
    SharedData *data = thread_arg->data; 

    while (data->total_meals < TOTAL_MEALS)
    {
        printf("Philosopher %d is thinking...\n", thread_arg->id);
        random_sleep(3);

        if (check_quota(data, thread_arg->id))
        {
            printf("Philosopher %d reached quota, skipping turn...\n", thread_arg->id);
            random_sleep(2);
            continue;
        }

        int left = thread_arg->id;
        int right = (thread_arg->id + 1) % N;

        int first = (rand() % 2) ? left : right;
        int second = (first == left) ? right : left;

        if (pthread_mutex_trylock(&data->forks[first]) == 0)
        {
            if (pthread_mutex_trylock(&data->forks[second]) == 0)
            {
                printf("Philosopher %d is eating...\n", thread_arg->id);
                random_sleep(2);

                // Update meals
                pthread_mutex_lock(&data->meal_mutex);
                data->meals_eaten[thread_arg->id]++;
                data->total_meals++;
                pthread_mutex_unlock(&data->meal_mutex);
                
                // Unlock forks
                pthread_mutex_unlock(&data->forks[second]);
                pthread_mutex_unlock(&data->forks[first]);
            }
            else
            {
                // Failed second fork
                pthread_mutex_unlock(&data->forks[first]);
                printf("Philosopher %d failed picking up second fork...\n", thread_arg->id);
                random_sleep(1);
            }
        }
        else
        {
            // Failed first fork
            printf("Philosopher %d failed to pick up a fork...dumbass...\n", thread_arg->id);
            random_sleep(1);
        }
    }

    return NULL;
}


int main()
{
    srand(time(NULL));

    pthread_t threads[N];
    ThreadArg args[N];
    
    SharedData data = {
        .meals_eaten = {0},
        .meal_mutex = PTHREAD_MUTEX_INITIALIZER,
        .total_meals = 0
    };

    // Initialize forks (utensil) and thread arguments
    for (int i = 0; i < N; i++)
    {
        pthread_mutex_init(&data.forks[i], NULL);
        args[i] = (ThreadArg){ .data = &data, .id = i};
    }

    for (int i = 0; i < N; i++)
    {
        pthread_create(&threads[i], NULL, philosopher, &args[i]);
    }

    for (int i = 0; i < N; i++)
    {
        pthread_join(threads[i], NULL);
    }

    // Destroy mutexes (never reached in this demo)
    for (int i = 0; i < N; i++) 
    {
        pthread_mutex_destroy(&data.forks[i]);
    }

    pthread_mutex_destroy(&data.meal_mutex);

    return 0;
}