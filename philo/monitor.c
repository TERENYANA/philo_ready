/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/18 13:47:51 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/18 13:47:55 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "philo.h"
 
static bool	philosopher_died(t_philo *philo)
{
	long	last_meal;
	long	elapsed;
 
	if (get_bool(&philo->philo_mutex, &philo->full))
		return (false);
	last_meal = get_long(&philo->philo_mutex, &philo->last_meal_time);
	elapsed = get_time(MILLISECOND) - last_meal;
	if (elapsed >= philo->table->time_to_die)
		return (true);
	return (false);
}
 
static bool	all_philos_full(t_table *table)
{
	int	i;
 
	if (table->nbr_limit_meals <= 0)
		return (false);
	i = 0;
	while (i < table->philo_nbr)
	{
		if (!get_bool(&table->philos[i].philo_mutex, &table->philos[i].full))
			return (false);
		i++;
	}
	return (true);
}
 
static bool	check_deaths(t_table *table)
{
	int	i;
 
	i = 0;
	while (i < table->philo_nbr)
	{
		if (philosopher_died(table->philos + i))
		{
			set_bool(&table->table_mutex, &table->end_simulation, true);
			write_status(DIED, table->philos + i);
			return (true);
		}
		i++;
	}
	return (false);
}
 
void	*monitor_routine(void *data)
{
	t_table	*table;
	long	sleep_us;
 
	table = (t_table *)data;
	wait_all_threads(table);
	if (table->philo_nbr <= 100)
		sleep_us = 400;
	else if (table->philo_nbr <= 200)
		sleep_us = 700;
	else if (table->philo_nbr <= 400)
		sleep_us = 1500;
	else
		sleep_us = 2000;
	while (!simulation_finished(table))
	{
		if (check_deaths(table))
			return (NULL);
		if (all_philos_full(table))
		{
			set_bool(&table->table_mutex, &table->end_simulation, true);
			return (NULL);
		}
		usleep(sleep_us);
	}
	return (NULL);
}