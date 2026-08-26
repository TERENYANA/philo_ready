/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   philo.h                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@student.42.fr>            +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/26 14:28:08 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/26 14:48:24 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PHILO_H
# define PHILO_H

# include <errno.h>
# include <limits.h>
# include <pthread.h>
# include <stdbool.h>
# include <stdio.h>
# include <stdlib.h>
# include <sys/time.h>
# include <unistd.h>

# define RED     "\033[31m"
# define GREEN   "\033[32m"
# define YELLOW  "\033[33m"
# define BLUE    "\033[34m"
# define MAGENTA "\033[35m"
# define CYAN    "\033[36m"
# define WHITE   "\033[37m"
# define RESET   "\033[0m"

typedef struct s_table	t_table;
typedef pthread_mutex_t	t_mtx;

typedef struct s_fork
{
	t_mtx	fork;
	t_mtx	state_mutex;
	bool	is_locked;
	int		fork_id;
}	t_fork;

typedef struct s_philo
{
	int			id;
	long		meals_counter;
	bool		full;
	long		last_meal_time;
	t_mtx		philo_mutex;
	t_fork		*first_fork;
	t_fork		*second_fork;
	pthread_t	thread_id;
	t_table		*table;
}	t_philo;

struct s_table
{
	long		philo_nbr;
	long		time_to_die;
	long		time_to_eat;
	long		time_to_sleep;
	long		nbr_limit_meals;
	long		start_simulation;
	bool		end_simulation;
	bool		all_threads_ready;
	t_mtx		table_mutex;
	t_mtx		write_mutex;

	t_fork		*forks;
	t_philo		*philos;
};

typedef enum e_time_code
{
	SECOND,
	MILLISECOND,
	MICROSECOND,
}	t_time_code;

typedef enum e_opcode
{
	LOCK,
	UNLOCK,
	INIT,
	DESTROY,
	CREATE,
	JOIN,
	DETACH,
}	t_opcode;

typedef enum e_status
{
	EATING,
	SLEEPING,
	THINKING,
	TAKE_FIRST_FORK,
	TAKE_SECOND_FORK,
	DIED,
}	t_philo_status;

/* utils.c */
void	error_exit(const char *error);
long	get_time(t_time_code time_code);
void	fix_usleep(long usec, t_table *table);
void	clean(t_table *table);

/* parsing.c */
void	parser(t_table *table, char **argv);
bool	is_digit(char c);
bool	is_space(char c);
void	check_int_overflow(const char *str);

/* safe_functions.c */
void	*safe_malloc(size_t bytes);
void	safe_thread_handle(pthread_t *thread, t_opcode opcode,
			void *(*foo)(void *), void *data);
void	safe_mutex_handle(t_mtx *mutex, t_opcode opcode);

/* get_set.c */
bool	simulation_finished(t_table *table);
long	get_long(t_mtx *mutex, long *value);
void	set_long(t_mtx *mutex, long *dest, long value);
bool	get_bool(t_mtx *mutex, bool *value);
void	set_bool(t_mtx *mutex, bool *dest, bool value);

/* eating.c */
void	*philo_routine(void *data);

/* monitor.c */
void	*monitor_routine(void *data);

/* init.c */
void	data_init(t_table *table);

/* eating_start.c */
void	eating_start(t_table *table);

/* write.c */
void	write_status(t_philo_status status, t_philo *philo);

/* routine_utils.c */
void	wait_all_threads(t_table *table);
void	initial_offset(t_philo *philo);

/* fork_utils.c */
bool	my_trylock(t_fork *fork);
void	my_unlock(t_fork *fork);
bool	try_pickup_forks(t_philo *philo);

#endif
