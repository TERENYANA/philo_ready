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
 
static const char	*status_str(t_philo_status status)
{
	if (status == TAKE_FIRST_FORK || status == TAKE_SECOND_FORK)
		return (" has taken a fork\n");
	else if (status == EATING)
		return (" is eating\n");
	else if (status == SLEEPING)
		return (" is sleeping\n");
	else if (status == THINKING)
		return (" is thinking\n");
	else
		return (" died\n");
}
 
void	write_status(t_philo_status status, t_philo *philo)
{
	char	buf[64];
	long	ts;
	int		len;
 
	if (status != DIED && simulation_finished(philo->table))
		return ;
	ts = get_time(MILLISECOND) - philo->table->start_simulation;
	len = snprintf(buf, sizeof(buf), "%ld %d%s",
			ts, philo->id, status_str(status));
	safe_mutex_handle(&philo->table->write_mutex, LOCK);
	write(1, buf, len);
	safe_mutex_handle(&philo->table->write_mutex, UNLOCK);
}
