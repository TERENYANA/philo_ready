#include "philo.h"

void wait_all_threads(t_table *table)
{
    while (!get_bool(&table->table_mutex, &table->all_threads_ready))
        usleep(100);
}

static void eat(t_philo *philo)
{
    if (philo->table->philo_nbr == 1)
    {
        safe_mutex_handle(&philo->first_fork->fork, LOCK);
        write_status(TAKE_FIRST_FORK, philo);
        fix_usleep(philo->table->time_to_die * 1000, philo->table);
        safe_mutex_handle(&philo->first_fork->fork, UNLOCK);
        return;
    }

    safe_mutex_handle(&philo->first_fork->fork, LOCK);
    write_status(TAKE_FIRST_FORK, philo);
    safe_mutex_handle(&philo->second_fork->fork, LOCK);
    write_status(TAKE_SECOND_FORK, philo);
    set_long(&philo->table->table_mutex, &philo->last_meal_time, get_time(MILLISECOND));
    philo->meals_counter++;
    write_status(EATING, philo);
    fix_usleep(philo->table->time_to_eat * 1000, philo->table);
    
    if (philo->table->nbr_limit_meals > 0 && philo->meals_counter >= philo->table->nbr_limit_meals)
        set_bool(&philo->table->table_mutex, &philo->full, true);
        
    safe_mutex_handle(&philo->second_fork->fork, UNLOCK);
    safe_mutex_handle(&philo->first_fork->fork, UNLOCK);
}

static void think(t_philo *philo)
{
    long think_time;

    write_status(THINKING, philo);
    if (philo->table->philo_nbr % 2 == 0)
        return;
    // Smart thinking time optimization for odd number of philosophers
    think_time = (philo->table->time_to_eat * 2) - philo->table->time_to_sleep;
    if (think_time < 0)
        think_time = 0;
    fix_usleep(think_time * 1000, philo->table);
}

static void initial_offset(t_philo *philo)
{
    // Stagger even-numbered philosophers slightly to avoid fork contention deadlock
    if (philo->id % 2 == 0)
        usleep(10000);
}

void *philo_routine(void *data)
{
    t_philo *philo;

    philo = (t_philo *)data;
    wait_all_threads(philo->table);
    
    set_long(&philo->table->table_mutex, &philo->last_meal_time, get_time(MILLISECOND));
    initial_offset(philo);
    
    while (!simulation_finished(philo->table))
    {
        if (get_bool(&philo->table->table_mutex, &philo->full))
            break;
        eat(philo);
        if (simulation_finished(philo->table))
            break;
        write_status(SLEEPING, philo);
        fix_usleep(philo->table->time_to_sleep * 1000, philo->table);
        think(philo);
    }
    return (NULL);
}

static bool philosopher_died(t_philo *philo)
{
    long last_meal;
    long elapsed;

    if (get_bool(&philo->table->table_mutex, &philo->full))
        return (false);
    last_meal = get_long(&philo->table->table_mutex, &philo->last_meal_time);
    elapsed = get_time(MILLISECOND) - last_meal;
    
    if (elapsed >= philo->table->time_to_die)
        return (true);
    return (false);
}

static bool all_philos_full(t_table *table)
{
    int i;

    if (table->nbr_limit_meals <= 0)
    {
        return (false);
    }
    i = 0;
    while (i < table->philo_nbr)
    {
        if (!get_bool(&table->table_mutex, &table->philos[i].full))
            return (false);
        i++;
    }
    return (true);
}

void *monitor_routine(void *data)
{
    t_table *table;
    int i;

    table = (t_table *)data;
    wait_all_threads(table);
    while (!simulation_finished(table))
    {
        i = 0;
        while (i < table->philo_nbr)
        {
            if (philosopher_died(table->philos + i))
            {
                set_bool(&table->table_mutex, &table->end_simulation, true);
                write_status(DIED, table->philos + i);
                return (NULL);
            }
            i++;
        }
        if (all_philos_full(table))
        {
            set_bool(&table->table_mutex, &table->end_simulation, true);
            return (NULL);
        }
        usleep(500);
    }
    return (NULL);
}