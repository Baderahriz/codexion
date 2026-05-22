/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bahriz <marvin@42.fr>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 20:56:56 by bahriz            #+#    #+#             */
/*   Updated: 2026/05/09 20:56:59 by bahriz           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	wake_all_dongles(t_sim *sim)
{
	int	j;

	j = 0;
	while (j < sim->num_coders)
	{
		pthread_mutex_lock(&sim->dongles[j].mutex);
		pthread_cond_broadcast(&sim->dongles[j].cond);
		pthread_mutex_unlock(&sim->dongles[j].mutex);
		j++;
	}
}

static int	all_done(t_monitor *data)
{
	int	j;
	int	count;

	j = 0;
	while (j < data->sim->num_coders)
	{
		pthread_mutex_lock(&data->coders[j].coder_mutex);
		count = data->coders[j].sim_count;
		pthread_mutex_unlock(&data->coders[j].coder_mutex);
		if (count < data->sim->compiles_required)
			return (0);
		j++;
	}
	return (1);
}

static int	handle_burnout(t_monitor *data, int id)
{
	pthread_mutex_lock(&data->sim->stop_mutex);
	data->sim->stop_flag = 1;
	pthread_mutex_unlock(&data->sim->stop_mutex);
	log_action(data->sim, data->coders[id].id, "burned out");
	wake_all_dongles(data->sim);
	return (1);
}

static int	check_coders(t_monitor *data)
{
	int		i;
	long	time;
	int		count;

	i = 0;
	count = 0;
	time = 0;
	while (i < data->sim->num_coders)
	{
		pthread_mutex_lock(&data->coders[i].coder_mutex);
		time = get_time_ms() - data->coders[i].last_compile_start;
		count = data->coders[i].compile_count;
		pthread_mutex_unlock(&data->coders[i].coder_mutex);
		if (time > data->sim->time_to_burnout
			&& count != data->sim->compiles_required)
			return (handle_burnout(data, i));
		if (count != data->sim->compiles_required)
			break ;
		i++;
	}
	return (0);
}

void	*monitor_routine(void *args)
{
	t_monitor	*data;

	data = (t_monitor *)args;
	while (1)
	{
		usleep(500);
		if (check_stop(data->sim))
			return (NULL);
		if (check_coders(data))
			return (NULL);
		if (all_done(data))
		{
			pthread_mutex_lock(&data->sim->stop_mutex);
			data->sim->stop_flag = 1;
			pthread_mutex_unlock(&data->sim->stop_mutex);
			wake_all_dongles(data->sim);
			return (NULL);
		}
	}
	return (NULL);
}
