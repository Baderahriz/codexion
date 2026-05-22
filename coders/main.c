/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bahriz <marvin@42.fr>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 20:58:00 by bahriz            #+#    #+#             */
/*   Updated: 2026/05/09 20:58:03 by bahriz           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static int	setup_sim(t_sim *sim, t_coder **coders, pthread_t **threads)
{
	pthread_mutex_init(&sim->log_mutex, NULL);
	pthread_mutex_init(&sim->stop_mutex, NULL);
	*coders = malloc(sizeof(t_coder) * sim->num_coders);
	*threads = malloc(sizeof(pthread_t) * sim->num_coders);
	sim->dongles = malloc(sizeof(t_dongle) * sim->num_coders);
	if (!*coders || !*threads || !sim->dongles)
	{
		pthread_mutex_destroy(&sim->log_mutex);
		pthread_mutex_destroy(&sim->stop_mutex);
		free(*threads);
		free(*coders);
		free(sim->dongles);
		return (fprintf(stderr, "malloc failed\n"), 0);
	}
	sim->start_time = get_time_ms();
	sim->stop_flag = 0;
	return (1);
}

static void	init_dongles(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->num_coders)
	{
		sim->dongles[i].id = i;
		sim->dongles[i].available_at = 0;
		sim->dongles[i].queue_size = 0;
		pthread_mutex_init(&sim->dongles[i].mutex, NULL);
		pthread_cond_init(&sim->dongles[i].cond, NULL);
		i++;
	}
}

static void	init_coders(t_sim *sim, t_coder *coders)
{
	int	i;

	i = 0;
	while (i < sim->num_coders)
	{
		coders[i].id = i + 1;
		coders[i].compile_count = 0;
		coders[i].sim_count = 0;
		coders[i].last_compile_start = sim->start_time;
		coders[i].sim = sim;
		coders[i].left = &sim->dongles[i];
		coders[i].right = &sim->dongles[(i + 1) % sim->num_coders];
		pthread_mutex_init(&coders[i].coder_mutex, NULL);
		i++;
	}
}

static void	run_simulation(t_sim *sim, t_coder *coders, pthread_t *threads,
		pthread_t *monitor)
{
	int	i;

	i = 0;
	while (i < sim->num_coders)
	{
		if (sim->num_coders != 1)
			pthread_create(&threads[i], NULL, coder_routine, &coders[i]);
		i++;
	}
	pthread_join(*monitor, NULL);
	i = 0;
	while (i < sim->num_coders)
	{
		if (sim->num_coders != 1)
			pthread_join(threads[i], NULL);
		i++;
	}
}

int	main(int argc, char **argv)
{
	t_sim		sim;
	t_coder		*coders;
	pthread_t	*threads;
	pthread_t	monitor_thread;
	t_monitor	monitor_data;

	memset(&sim, 0, sizeof(t_sim));
	if (!parse_args(argc, argv, &sim))
		return (1);
	if (!setup_sim(&sim, &coders, &threads))
		return (1);
	init_dongles(&sim);
	init_coders(&sim, coders);
	monitor_data.coders = coders;
	monitor_data.sim = &sim;
	pthread_create(&monitor_thread, NULL, monitor_routine, &monitor_data);
	run_simulation(&sim, coders, threads, &monitor_thread);
	pthread_mutex_destroy(&sim.log_mutex);
	pthread_mutex_destroy(&sim.stop_mutex);
	clean_up(&sim, coders);
	free(threads);
	free(coders);
	free(sim.dongles);
	return (0);
}
