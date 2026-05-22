/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   routine_utils.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bahriz <marvin@42.fr>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/10 18:06:20 by bahriz            #+#    #+#             */
/*   Updated: 2026/05/10 18:06:22 by bahriz           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	pick_dongles(t_coder *me, t_dongle **first, t_dongle **second)
{
	if (me->id % 2 == 0)
	{
		*first = me->left;
		*second = me->right;
	}
	else
	{
		usleep(1000);
		*first = me->right;
		*second = me->left;
	}
}

void	clean_up(t_sim *sim, t_coder *coders)
{
	int	i;

	i = 0;
	while (i < sim->num_coders)
	{
		pthread_mutex_destroy(&coders[i].coder_mutex);
		pthread_mutex_destroy(&sim->dongles[i].mutex);
		pthread_cond_destroy(&sim->dongles[i].cond);
		i++;
	}
}

void	count_simulation(t_coder *me)
{
	pthread_mutex_lock(&me->coder_mutex);
	me->sim_count++;
	pthread_mutex_unlock(&me->coder_mutex);
}

void	ft_msleep(t_coder	*coder,	long ms)
{
	long		end;

	end = get_time_ms() + ms;
	while (get_time_ms() < end)
	{
		pthread_mutex_lock(&coder->sim->stop_mutex);
		if (coder->sim->stop_flag == 1)
		{
			pthread_mutex_unlock(&coder->sim->stop_mutex);
			return ;
		}
		pthread_mutex_unlock(&coder->sim->stop_mutex);
		usleep(1000);
	}
}
