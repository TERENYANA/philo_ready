/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   eating.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/26 14:29:54 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/26 14:49:43 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "philo.h"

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
	my_unlock(philo->second_fork);
	my_unlock(philo->first_fork);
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

static void	sleep_phase(t_philo *philo)
{
	write_status(SLEEPING, philo);
	fix_usleep(philo->table->time_to_sleep * 1000, philo->table);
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
		sleep_phase(philo);
		think(philo);
	}
	return (NULL);
}
