/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   eating_start.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/18 13:57:53 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/18 13:57:56 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "philo.h"
 
static void	*one_philo_routine(void *data)
{
	t_philo	*philo;
 
	philo = (t_philo *)data;
	wait_all_threads(philo->table);
	safe_mutex_handle(&philo->first_fork->fork, LOCK);
	write_status(TAKE_FIRST_FORK, philo);
	fix_usleep(philo->table->time_to_die * 1000, philo->table);
	write_status(DIED, philo);
	safe_mutex_handle(&philo->first_fork->fork, UNLOCK);
	return (NULL);
}
 
static void	create_threads(t_table *table, pthread_t *monitor)
{
	int	i;
 
	i = 0;
	if (table->philo_nbr == 1)
	{
		safe_thread_handle(&table->philos[0].thread_id,
			CREATE, one_philo_routine, table->philos);
		return ;
	}
	while (i < table->philo_nbr)
	{
		safe_thread_handle(&table->philos[i].thread_id,
			CREATE, philo_routine, table->philos + i);
		i++;
	}
	safe_thread_handle(monitor, CREATE, monitor_routine, table);
}
 
static void	init_start_time(t_table *table)
{
	int	i;
 
	i = 0;
	table->start_simulation = get_time(MILLISECOND);
	while (i < table->philo_nbr)
	{
		set_long(&table->philos[i].philo_mutex,
			&table->philos[i].last_meal_time, table->start_simulation);
		i++;
	}
}
 
static void	join_all_threads(t_table *table, pthread_t *monitor)
{
	int	i;
 
	if (table->philo_nbr > 1)
		safe_thread_handle(monitor, JOIN, NULL, NULL);
	i = 0;
	while (i < table->philo_nbr)
	{
		safe_thread_handle(&table->philos[i].thread_id, JOIN, NULL, NULL);
		i++;
	}
}
 
void	eating_start(t_table *table)
{
	pthread_t	monitor;
 
	if (table->nbr_limit_meals == 0)
		return ;
	create_threads(table, &monitor);
	init_start_time(table);
	set_bool(&table->table_mutex, &table->all_threads_ready, true);
	join_all_threads(table, &monitor);
}