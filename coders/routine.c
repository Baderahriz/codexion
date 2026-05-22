/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   routine.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bahriz <marvin@42.fr>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 20:55:57 by bahriz            #+#    #+#             */
/*   Updated: 2026/05/11 20:31:22 by bahriz           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	acquire_dongle(t_coder *me, t_dongle *dongle)
{
	long			wait_ms;
	struct timespec	ts;

	while (heap_peek_coder_id(dongle) != me->id
		|| get_time_ms() < dongle->available_at)
	{
		if (check_stop(me->sim))
			return (1);
		wait_ms = dongle->available_at - get_time_ms();
		if (wait_ms <= 0)
			wait_ms = 10;
		set_timeout(&ts, wait_ms);
		pthread_cond_timedwait(&dongle->cond, &dongle->mutex, &ts);
	}
	return (0);
}

static void	release_dongles(t_coder *me, t_dongle *first, t_dongle *second)
{
	first->available_at = get_time_ms() + me->sim->dongle_cooldown;
	second->available_at = get_time_ms() + me->sim->dongle_cooldown;
	heap_extract_min(first);
	heap_extract_min(second);
	pthread_cond_broadcast(&first->cond);
	pthread_cond_broadcast(&second->cond);
	pthread_mutex_unlock(&second->mutex);
	pthread_mutex_unlock(&first->mutex);
}

static int	take_dongle(t_coder *me, t_dongle *d, t_dongle *to_unlock)
{
	t_waiter	w;

	pthread_mutex_lock(&d->mutex);
	w.coder_id = me->id;
	w.arrival_time = get_time_ms();
	w.deadline = me->last_compile_start + me->sim->time_to_burnout;
	heap_insert(d, w, me->sim->scheduler);
	if (acquire_dongle(me, d))
	{
		heap_extract_min(d);
		pthread_mutex_unlock(&d->mutex);
		if (to_unlock)
			pthread_mutex_unlock(&to_unlock->mutex);
		return (1);
	}
	log_action(me->sim, me->id, "has taken a dongle");
	return (0);
}

static void	compile_phase(t_coder *me, t_dongle *first, t_dongle *second)
{
	pthread_mutex_lock(&me->coder_mutex);
	me->last_compile_start = get_time_ms();
	pthread_mutex_unlock(&me->coder_mutex);
	log_action(me->sim, me->id, "is compiling");
	ft_msleep(me, me->sim->time_to_compile);
	pthread_mutex_lock(&me->coder_mutex);
	me->compile_count++;
	pthread_mutex_unlock(&me->coder_mutex);
	release_dongles(me, first, second);
	log_action(me->sim, me->id, "is debugging");
	ft_msleep(me, me->sim->time_to_debug);
}

void	*coder_routine(void *arg)
{
	t_dongle	*first;
	t_dongle	*second;
	t_coder		*me;

	me = (t_coder *)arg;
	while (me->compile_count < me->sim->compiles_required)
	{
		if (check_stop(me->sim))
			return (NULL);
		pick_dongles(me, &first, &second);
		if (take_dongle(me, first, NULL))
			return (NULL);
		if (take_dongle(me, second, first))
			return (NULL);
		compile_phase(me, first, second);
		if (check_stop(me->sim))
			return (NULL);
		log_action(me->sim, me->id, "is refactoring");
		ft_msleep(me, me->sim->time_to_refactor);
		count_simulation(me);
		if (check_stop(me->sim))
			return (NULL);
	}
	return (NULL);
}
