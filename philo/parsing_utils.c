/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parsing_utils.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/18 13:48:13 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/18 13:48:15 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "philo.h"

bool	is_digit(char c)
{
	return (c >= '0' && c <= '9');
}

bool	is_space(char c)
{
	return ((c >= 9 && c <= 13) || c == 32);
}

static int	count_digits(const char *str)
{
	int	len;

	len = 0;
	while (is_digit(str[len]))
		len++;
	return (len);
}

void	check_int_overflow(const char *str)
{
	int			i;
	int			len;
	const char	*max;

	while (*str == '0')
		str++;
	len = count_digits(str);
	if (len > 10)
		error_exit("Value too large (max INT_MAX)");
	if (len == 10)
	{
		max = "2147483647";
		i = 0;
		while (i < 10 && str[i] == max[i])
			i++;
		if (i < 10 && str[i] > max[i])
			error_exit("Value too large (max INT_MAX)");
	}
}
