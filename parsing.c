/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parsing.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/18 14:01:42 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/18 14:02:40 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "philo.h"

static const char	*valid_input(const char *str)
{
	const char	*n;

	while (is_space(*str))
		str++;
	if (*str == '+')
		str++;
	else if (*str == '-')
		error_exit("Only positive values are accepted");
	if (!is_digit(*str))
		error_exit("Invalid input: not a number");
	n = str;
	check_int_overflow(str);
	return (n);
}

static long	ft_atoil(const char *str)
{
	long	n;

	n = 0;
	str = valid_input(str);
	while (is_digit(*str))
	{
		n = (n * 10) + (*str - '0');
		str++;
	}
	if (*str != '\0')
		error_exit("Invalid input: not a number");
	return (n);
}

static void	check_meals_arg(t_table *table, char *arg)
{
	if (arg)
	{
		table->nbr_limit_meals = ft_atoil(arg);
		if (table->nbr_limit_meals <= 0)
			error_exit("Number of meals must be greater than 0");
	}
	else
		table->nbr_limit_meals = -1;
}

void	parser(t_table *table, char **argv)
{
	table->philo_nbr = ft_atoil(argv[1]);
	if (table->philo_nbr == 0)
		error_exit("Number of philosophers must be greater than 0");
	table->time_to_die = ft_atoil(argv[2]);
	table->time_to_eat = ft_atoil(argv[3]);
	table->time_to_sleep = ft_atoil(argv[4]);
	if (table->time_to_die < 60
		|| table->time_to_eat < 60
		|| table->time_to_sleep < 60)
		error_exit("Timestamps must be >= 60 ms");
	check_meals_arg(table, argv[5]);
}
