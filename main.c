/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/18 13:47:34 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/18 13:47:36 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "philo.h"

int	main(int argc, char **argv)
{
	t_table	table;

	if (argc == 5 || argc == 6)
	{
		parser(&table, argv);
		data_init(&table);
		eating_start(&table);
		clean(&table);
	}
	else
		error_exit("Wrong number of arguments\n"
			GREEN "Usage: ./philo nbr t_die t_eat t_sleep [max_meals]" RESET);
	return (0);
}
