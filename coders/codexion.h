/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bahriz <marvin@42.fr>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 20:49:02 by bahriz            #+#    #+#             */
/*   Updated: 2026/05/09 20:49:05 by bahriz           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <sys/time.h>
# include <time.h>
# include <unistd.h>

# define SCHED_FIFO_MODE 0
# define SCHED_EDF_MODE 1

typedef struct s_waiter
{
	int				coder_id;
	long			arrival_time;
	long			deadline;
}					t_waiter;

typedef struct s_dongle
{
	int				id;
	pthread_mutex_t	mutex;
	pthread_cond_t	cond;
	long			available_at;
	t_waiter		queue[2];
	int				queue_size;
}					t_dongle;

typedef struct s_sim
{
	int				num_coders;
	long			time_to_burnout;
	long			time_to_compile;
	long			time_to_debug;
	long			time_to_refactor;
	int				compiles_required;
	long			dongle_cooldown;
	int				scheduler;
	long			start_time;
	int				stop_flag;
	pthread_mutex_t	log_mutex;
	pthread_mutex_t	stop_mutex;
	t_dongle		*dongles;
}					t_sim;

typedef struct s_coder
{
	int				id;
	int				compile_count;
	int				sim_count;
	long			last_compile_start;
	t_sim			*sim;
	t_dongle		*left;
	t_dongle		*right;
	pthread_mutex_t	coder_mutex;
}					t_coder;
typedef struct s_monitor
{
	t_sim			*sim;
	t_coder			*coders;
}					t_monitor;

long				get_time_ms(void);
long				get_elapsed_ms(long start);
void				log_action(t_sim *sim, int id, char *action);
void				set_timeout(struct timespec *ts, long wait_ms);
int					check_stop(t_sim *sim);

void				*coder_routine(void *arg);

int					parse_args(int argc, char **argv, t_sim *sim);

void				heap_insert(t_dongle *dongle, t_waiter w, int scheduler);
void				heap_extract_min(t_dongle *dongle);
int					heap_peek_coder_id(t_dongle *dongle);

int					waiter_compare(t_waiter *a, t_waiter *b, int scheduler);
void				waiter_swap(t_waiter *a, t_waiter *b);

void				*monitor_routine(void *args);
void				pick_dongles(t_coder *me, t_dongle **f, t_dongle **s);
void				clean_up(t_sim *sim, t_coder *coders);
void				count_simulation(t_coder *me);
void				ft_msleep(t_coder *coder, long ms);
#endif
