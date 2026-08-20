/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   eating.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/18 13:49:56 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/18 13:49:58 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "philo.h"
 
void	wait_all_threads(t_table *table)
{
	while (!get_bool(&table->table_mutex, &table->all_threads_ready))
		usleep(100);
}
 
/*
 ** Chandy-Misra-вдохновлённый подход: пытаемся взять ОБЕ вилки атомарно.
 ** Если вторую не удаётся взять сразу — отпускаем первую, спим, retry.
 ** Это предотвращает starvation: никто не держит one_fork пока ждёт second.
 */
static bool	try_pickup_forks(t_philo *philo)
{
	if (pthread_mutex_trylock(&philo->first_fork->fork) != 0)
		return (false);
	if (pthread_mutex_trylock(&philo->second_fork->fork) != 0)
	{
		pthread_mutex_unlock(&philo->first_fork->fork);
		return (false);
	}
	return (true);
}
 
static void	eat(t_philo *philo)
{
	while (!try_pickup_forks(philo))
	{
		if (simulation_finished(philo->table))
			return ;
		usleep(200);
	}
	write_status(TAKE_FIRST_FORK, philo);
	write_status(TAKE_SECOND_FORK, philo);
	set_long(&philo->philo_mutex,
		&philo->last_meal_time, get_time(MILLISECOND));
	philo->meals_counter++;
	write_status(EATING, philo);
	fix_usleep(philo->table->time_to_eat * 1000, philo->table);
	if (philo->table->nbr_limit_meals > 0
		&& philo->meals_counter >= philo->table->nbr_limit_meals)
		set_bool(&philo->philo_mutex, &philo->full, true);
	safe_mutex_handle(&philo->second_fork->fork, UNLOCK);
	safe_mutex_handle(&philo->first_fork->fork, UNLOCK);
}
 
static void	think(t_philo *philo)
{
	long	think_time;
 
	write_status(THINKING, philo);
	if (philo->table->philo_nbr % 2 == 0 && philo->table->philo_nbr <= 200)
		return ;
	think_time = (philo->table->time_to_eat * 2)
		- philo->table->time_to_sleep;
	if (think_time < 0)
		think_time = 0;
	if (philo->table->philo_nbr > 400)
		think_time += (philo->id % 10);
	fix_usleep(think_time * 1000, philo->table);
}
 
static void	initial_offset(t_philo *philo)
{
	if (philo->table->philo_nbr > 400)
		usleep(philo->id * 50);
	else if (philo->table->philo_nbr > 200)
		usleep((philo->id % 40) * 500);
	else if (philo->id % 2 == 0)
		usleep(10000);
}
 
void	*philo_routine(void *data)
{
	t_philo	*philo;
 
	philo = (t_philo *)data;
	wait_all_threads(philo->table);
	initial_offset(philo);
	while (!simulation_finished(philo->table))
	{
		if (get_bool(&philo->philo_mutex, &philo->full))
			break ;
		eat(philo);
		if (simulation_finished(philo->table))
			break ;
		write_status(SLEEPING, philo);
		fix_usleep(philo->table->time_to_sleep * 1000, philo->table);
		think(philo);
	}
	return (NULL);
}