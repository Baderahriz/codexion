/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bahriz <marvin@42.fr>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 20:54:00 by bahriz            #+#    #+#             */
/*   Updated: 2026/05/09 20:54:02 by bahriz           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	set_timeout(struct timespec *ts, long wait_ms)
{
	struct timeval	now;

	gettimeofday(&now, NULL);
	ts->tv_sec = now.tv_sec + wait_ms / 1000;
	ts->tv_nsec = (now.tv_usec + (wait_ms % 1000) * 1000) * 1000;
	if (ts->tv_nsec >= 1000000000)
	{
		ts->tv_sec++;
		ts->tv_nsec -= 1000000000;
	}
}

long	get_time_ms(void)
{
	struct timeval	now;

	gettimeofday(&now, NULL);
	return ((now.tv_sec * 1000) + (now.tv_usec / 1000));
}

long	get_elapsed_ms(long start)
{
	return (get_time_ms() - start);
}

void	log_action(t_sim *sim, int id, char *action)
{
	long	elapsed;

	pthread_mutex_lock(&sim->log_mutex);
	pthread_mutex_lock(&sim->stop_mutex);
	if (sim->stop_flag && strcmp(action, "burned out") != 0)
	{
		pthread_mutex_unlock(&sim->stop_mutex);
		pthread_mutex_unlock(&sim->log_mutex);
		return ;
	}
	pthread_mutex_unlock(&sim->stop_mutex);
	elapsed = get_elapsed_ms(sim->start_time);
	printf("%ld %d %s\n", elapsed, id, action);
	pthread_mutex_unlock(&sim->log_mutex);
}

int	check_stop(t_sim *sim)
{
	int	flag;

	pthread_mutex_lock(&sim->stop_mutex);
	flag = sim->stop_flag;
	pthread_mutex_unlock(&sim->stop_mutex);
	return (flag);
}
