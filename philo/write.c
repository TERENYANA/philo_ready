/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   write.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/18 13:49:34 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/20 14:08:43 by yyuskiv          ###   ########.fr       */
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
 
static int	put_long(char *buf, int pos, long n)
{
	char	tmp[20];
	int		i;
 
	i = 0;
	if (n == 0)
	{
		buf[pos++] = '0';
		return (pos);
	}
	while (n > 0)
	{
		tmp[i++] = (char)('0' + (n % 10));
		n /= 10;
	}
	while (i > 0)
		buf[pos++] = tmp[--i];
	return (pos);
}
 
static int	put_str(char *buf, int pos, const char *s)
{
	while (*s)
		buf[pos++] = *s++;
	return (pos);
}
 
void	write_status(t_philo_status status, t_philo *philo)
{
	char	buf[64];
	long	ts;
	int		len;
 
	if (status != DIED && simulation_finished(philo->table))
		return ;
	ts = get_time(MILLISECOND) - philo->table->start_simulation;
	len = put_long(buf, 0, ts);
	buf[len++] = ' ';
	len = put_long(buf, len, philo->id);
	len = put_str(buf, len, status_str(status));
	safe_mutex_handle(&philo->table->write_mutex, LOCK);
	write(1, buf, len);
	safe_mutex_handle(&philo->table->write_mutex, UNLOCK);
}