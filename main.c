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