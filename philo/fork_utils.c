/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   fork_utils.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/26 14:33:28 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/26 14:34:25 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "philo.h"

/*
 ** my_trylock — custom trylock through test-and-set with state_mutex.
 ** Uses only LOCK/UNLOCK (no pthread_mutex_trylock).
 ** Returns true if ok to "reserve" the fork, false if busy.
 */
bool	my_trylock(t_fork *fork)
{
	safe_mutex_handle(&fork->state_mutex, LOCK);
	if (fork->is_locked)
	{
		safe_mutex_handle(&fork->state_mutex, UNLOCK);
		return (false);
	}
	fork->is_locked = true;
	safe_mutex_handle(&fork->state_mutex, UNLOCK);
	safe_mutex_handle(&fork->fork, LOCK);
	return (true);
}

void	my_unlock(t_fork *fork)
{
	safe_mutex_handle(&fork->fork, UNLOCK);
	safe_mutex_handle(&fork->state_mutex, LOCK);
	fork->is_locked = false;
	safe_mutex_handle(&fork->state_mutex, UNLOCK);
}

/*
 ** try_pickup_forks — atomic take of both forks or none.
 ** Never holds one fork while waiting for the second → no starvation.
 */
bool	try_pickup_forks(t_philo *philo)
{
	if (!my_trylock(philo->first_fork))
		return (false);
	if (!my_trylock(philo->second_fork))
	{
		my_unlock(philo->first_fork);
		return (false);
	}
	return (true);
}
