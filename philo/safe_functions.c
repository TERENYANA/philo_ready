/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   safe_functions.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: yyuskiv <yyuskiv@learner.42.tech>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/08/18 13:48:40 by yyuskiv           #+#    #+#             */
/*   Updated: 2026/08/18 13:48:43 by yyuskiv          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "philo.h"

void	*safe_malloc(size_t bytes)
{
	void	*ret;

	ret = malloc(bytes);
	if (ret == NULL)
		error_exit("malloc failed");
	return (ret);
}

static void	handle_mutex_error(int status, t_opcode opcode)
{
	if (status == 0)
		return ;
	if (status == EINVAL && (opcode == LOCK || opcode == UNLOCK))
		error_exit("Invalid mutex (lock/unlock)");
	else if (status == EINVAL && opcode == INIT)
		error_exit("Invalid mutex attributes (init)");
	else if (status == EDEADLK)
		error_exit("Deadlock detected on mutex");
	else if (status == EPERM)
		error_exit("Thread does not own this mutex");
	else if (status == ENOMEM)
		error_exit("Not enough memory for mutex");
	else if (status == EBUSY)
		error_exit("Mutex is busy (destroy)");
	else
		error_exit("Unknown mutex error");
}

static void	handle_thread_error(int status, t_opcode opcode)
{
	if (status == 0)
		return ;
	if (status == EAGAIN)
		error_exit("No resources to create another thread");
	else if (status == EINVAL && opcode == CREATE)
		error_exit("Invalid thread attributes");
	else if (status == EINVAL && (opcode == JOIN || opcode == DETACH))
		error_exit("Thread not joinable");
	else if (status == ESRCH)
		error_exit("Thread ID not found");
	else if (status == EDEADLK)
		error_exit("Deadlock: thread joining itself");
	else if (status == EPERM)
		error_exit("Operation not permitted on thread");
	else
		error_exit("Unknown thread error");
}

void	safe_thread_handle(pthread_t *thread, t_opcode opcode,
		void *(*foo)(void *), void *data)
{
	int	status;

	status = 0;
	if (opcode == CREATE)
		status = pthread_create(thread, NULL, foo, data);
	else if (opcode == JOIN)
		status = pthread_join(*thread, NULL);
	else if (opcode == DETACH)
		status = pthread_detach(*thread);
	else
		error_exit("Wrong opcode for safe_thread_handle");
	handle_thread_error(status, opcode);
}

void	safe_mutex_handle(t_mtx *mutex, t_opcode opcode)
{
	int	status;

	status = 0;
	if (opcode == LOCK)
		status = pthread_mutex_lock(mutex);
	else if (opcode == UNLOCK)
		status = pthread_mutex_unlock(mutex);
	else if (opcode == INIT)
		status = pthread_mutex_init(mutex, NULL);
	else if (opcode == DESTROY)
		status = pthread_mutex_destroy(mutex);
	else
		error_exit("Wrong opcode for safe_mutex_handle");
	handle_mutex_error(status, opcode);
}
