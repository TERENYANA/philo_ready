/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   write.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/18 13:49:34 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/18 13:49:36 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "philo.h"

void	write_status(t_philo_status status, t_philo *philo)
{
	long	ts;

	ts = get_time(MILLISECOND) - philo->table->start_simulation;
	safe_mutex_handle(&philo->table->write_mutex, LOCK);
	if ((status == EATING || status == SLEEPING
			|| status == THINKING || status == TAKE_FIRST_FORK
			|| status == TAKE_SECOND_FORK)
		&& simulation_finished(philo->table))
	{
		safe_mutex_handle(&philo->table->write_mutex, UNLOCK);
		return ;
	}
	if (status == TAKE_FIRST_FORK || status == TAKE_SECOND_FORK)
		printf("%ld %d has taken a fork\n", ts, philo->id);
	else if (status == EATING)
		printf("%ld %d is eating\n", ts, philo->id);
	else if (status == SLEEPING)
		printf("%ld %d is sleeping\n", ts, philo->id);
	else if (status == THINKING)
		printf("%ld %d is thinking\n", ts, philo->id);
	else if (status == DIED)
		printf("%ld %d died\n", ts, philo->id);
	safe_mutex_handle(&philo->table->write_mutex, UNLOCK);
}
