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

static void	eat(t_philo *philo)
{
	safe_mutex_handle(&philo->first_fork->fork, LOCK);
	write_status(TAKE_FIRST_FORK, philo);
	safe_mutex_handle(&philo->second_fork->fork, LOCK);
	write_status(TAKE_SECOND_FORK, philo);
	set_long(&philo->table->table_mutex,
		&philo->last_meal_time,
		get_time(MILLISECOND));
	philo->meals_counter++;
	write_status(EATING, philo);
	fix_usleep(philo->table->time_to_eat * 1000, philo->table);
	if (philo->table->nbr_limit_meals > 0
		&& philo->meals_counter >= philo->table->nbr_limit_meals)
		set_bool(&philo->table->table_mutex, &philo->full, true);
	safe_mutex_handle(&philo->second_fork->fork, UNLOCK);
	safe_mutex_handle(&philo->first_fork->fork, UNLOCK);
}

static void	think(t_philo *philo)
{
	long	think_time;

	write_status(THINKING, philo);
	if (philo->table->philo_nbr % 2 == 0)
		return ;
	think_time = (philo->table->time_to_eat * 2)
		- philo->table->time_to_sleep;
	if (think_time < 0)
		think_time = 0;
	fix_usleep(think_time * 1000, philo->table);
}

void	*philo_routine(void *data)
{
	t_philo	*philo;

	philo = (t_philo *)data;
	wait_all_threads(philo->table);
	set_long(&philo->table->table_mutex,
		&philo->last_meal_time, get_time(MILLISECOND));
	if (philo->id % 2 == 0)
		usleep(10000);
	while (!simulation_finished(philo->table))
	{
		if (get_bool(&philo->table->table_mutex, &philo->full))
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
