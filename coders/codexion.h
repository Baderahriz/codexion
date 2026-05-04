#include<stdio.h>
#include <sys/time.h>
#include <pthread.h>

typedef struct s_sim
{
    int number_of_coders; 
    long time_to_burnout;
    long time_to_compile;
    long time_to_debug;
    long time_to_refactor ;
    int number_of_compiles_required; 
    long dongle_cooldown; 
    int scheduler;
    int stop_flag;
    long start_time;
    pthread_mutex_t mutex_log;
} t_sim;

typedef struct s_waiter
{
    int coder_id;
    long priority;

} t_waiter;

typedef struct s_dongle
{
    int id;
    int is_available;
    long available_at;
    pthread_mutex_t mutex;
    t_waiter queue[2];
    int queue_size;

} t_dongle;



typedef struct s_coder
{
    int id;
    int compile_count;
    long last_compile_start;
    t_dongle *left;
    t_dongle *right;
    t_sim *sim;
} t_coder;

long    get_time_ms()
{
    struct timeval tv;
    gettimeofday(&tv,NULL);
    return (tv.tv_sec * 1000 + tv.tv_usec / 1000);
}
long get_passed_ms(long start)
{
    return get_time_ms() - start;
}

void print_log(t_sim *sim, int id, char *log)
{
    long passed_ms;
    pthread_mutex_lock(&sim->mutex_log);
    passed_ms = get_passed_ms(sim->start_time);
    printf("%ld %d %s\n",passed_ms,id,log);
    pthread_mutex_unlock(&sim->mutex_log);
}
static void	waiter_swap(t_waiter *a, t_waiter *b)
{
	t_waiter	tmp;

	tmp = *a;
	*a = *b;
	*b = tmp;
}

void heap_insert(t_dongle *dongle, t_waiter waiter)
{
    dongle->queue[dongle->queue_size] = waiter;
    dongle->queue_size ++;
    if (dongle->queue_size == 2)
    {
        if(dongle->queue[0].priority > dongle->queue[1].priority)
            waiter_swap(&dongle->queue[0], &dongle->queue[1]);
    }
}


// void take_dongle(t_coder *coder, t_dongle *dongle)
// {
//     t
//     pthread_mutex_lock(&dongle->mutex);
//     insert_to_heap(coder->id);

//     while (condition)
//     {
//         /* code */
//     }
    
// }