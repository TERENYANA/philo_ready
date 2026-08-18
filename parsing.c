#include "philo.h"

static inline bool	is_digit(char c)
{
	return (c >= '0' && c <= '9');
}

static inline bool	is_space(char c)
{
	return ((c >= 9 && c <= 13) || c == 32);
}

static void check_int_overflow(const char *str)
{
    int         i;
    int         len;
    const char  *max;

    while (*str == '0')
        str++;
    len = 0;
    while (is_digit(str[len]))
        len++;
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

static const char   *valid_input(const char *str)
{
    const char  *n;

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

static long ft_atoil(const char *str)
{
    long    n;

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

void    parser(t_table *table, char **argv)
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
        
    if (argv[5])
    {
        table->nbr_limit_meals = ft_atoil(argv[5]);
        if (table->nbr_limit_meals <= 0)
            error_exit("Number of meals must be greater than 0");
    }
    else
        table->nbr_limit_meals = -1;
}