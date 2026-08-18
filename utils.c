#include "philo.h"

long get_time(t_time_code time_code)
{
    struct timeval tv;

    if (gettimeofday(&tv, NULL))
        error_exit("gettimeofday failed");
    if (time_code == SECOND)
        return (tv.tv_sec);
    else if (time_code == MILLISECOND)
        return (tv.tv_sec * 1000L + tv.tv_usec / 1000);
    else if (time_code == MICROSECOND)
        return (tv.tv_sec * 1000000L + tv.tv_usec);
    else
        error_exit("Wrong time_code in get_time");
    return (-1);
}

void fix_usleep(long usec, t_table *table)
{
    long start;
    long elapsed;
    long rem;

    start = get_time(MICROSECOND);
    while (get_time(MICROSECOND) - start < usec)
    {
        if (simulation_finished(table))
            break;
        
        elapsed = get_time(MICROSECOND) - start;
        rem = usec - elapsed;
        
        if (rem > 10000)
        {
            usleep(5000); // Sleep in 5ms chunks to stay responsive
        }
        else if (rem > 1000)
        {
            usleep(rem / 2);
        }
        else
        {
            while (get_time(MICROSECOND) - start < usec)
            {
                if (simulation_finished(table))
                    break;
            }
        }
    }
}

void error_exit(const char *error)
{
    printf(RED "%s\n" RESET, error);
    exit(EXIT_FAILURE);
}

void clean(t_table *table)
{
    int i;

    i = 0;
    while (i < table->philo_nbr)
    {
        safe_mutex_handle(&table->forks[i].fork, DESTROY);
        i++;
    }
    safe_mutex_handle(&table->table_mutex, DESTROY);
    safe_mutex_handle(&table->write_mutex, DESTROY);
    free(table->forks);
    free(table->philos);
}