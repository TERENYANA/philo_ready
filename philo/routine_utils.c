/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   routine_utils.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/26 14:29:24 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/26 14:29:37 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "philo.h"

void	wait_all_threads(t_table *table)
{
	while (!get_bool(&table->table_mutex, &table->all_threads_ready))
		usleep(100);
}

void	initial_offset(t_philo *philo)
{
	if (philo->table->philo_nbr > 400)
		usleep(philo->id * 50);
	else if (philo->table->philo_nbr > 200)
		usleep((philo->id % 40) * 500);
	else if (philo->id % 2 == 0)
		usleep(10000);
}
