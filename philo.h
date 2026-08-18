#ifndef PHILO_H
#define PHILO_H

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <unistd.h>

#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN "\033[36m"
#define WHITE "\033[37m"
#define RESET "\033[0m"

typedef struct s_table t_table;
typedef pthread_mutex_t t_mtx;

typedef struct s_fork
{
	t_mtx fork;
	int fork_id;
} t_fork;

typedef struct s_philo
{
	int id;
	long meals_counter;
	bool full;
	long last_meal_time; /* en millisecondes */
	t_fork *first_fork;
	t_fork *second_fork;
	pthread_t thread_id;
	t_table *table;
} t_philo;

struct s_table
{
	long philo_nbr;
	long time_to_die;	/* stocké en microsecondes */
	long time_to_eat;	/* stocké en microsecondes */
	long time_to_sleep; /* stocké en microsecondes */
	long nbr_limit_meals;
	long start_simulation; /* en millisecondes */
	bool end_simulation;
	bool all_threads_ready;
	t_mtx table_mutex;
	t_mtx write_mutex;
	t_fork *forks;
	t_philo *philos;
};

typedef enum e_time_code
{
	SECOND,
	MILLISECOND,
	MICROSECOND,
} t_time_code;

typedef enum e_opcode
{
	LOCK,
	UNLOCK,
	INIT,
	DESTROY,
	CREATE,
	JOIN,
	DETACH,
} t_opcode;

typedef enum e_status
{
	EATING,
	SLEEPING,
	THINKING,
	TAKE_FIRST_FORK,
	TAKE_SECOND_FORK,
	DIED,
} t_philo_status;

void error_exit(const char *error);
long get_time(t_time_code time_code);
void fix_usleep(long usec, t_table *table);
void clean(t_table *table);

void parser(t_table *table, char **argv);

void *safe_malloc(size_t bytes);
void safe_thread_handle(pthread_t *thread, t_opcode opcode,
						void *(*foo)(void *), void *data);
void safe_mutex_handle(t_mtx *mutex, t_opcode opcode);

bool simulation_finished(t_table *table);
long get_long(t_mtx *mutex, long *value);
void set_long(t_mtx *mutex, long *dest, long value);
bool get_bool(t_mtx *mutex, bool *value);
void set_bool(t_mtx *mutex, bool *dest, bool value);

void wait_all_threads(t_table *table);
void *philo_routine(void *data);
void *monitor_routine(void *data);

void data_init(t_table *table);

void eating_start(t_table *table);

void write_status(t_philo_status status, t_philo *philo);

#endif