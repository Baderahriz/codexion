/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parsing.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bahriz <marvin@42.fr>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 20:56:23 by bahriz            #+#    #+#             */
/*   Updated: 2026/05/09 20:56:26 by bahriz           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static long	safe_atoi(const char *s)
{
	long	result;
	int		i;

	if (!s || !s[0])
		return (-1);
	result = 0;
	i = 0;
	while (s[i])
	{
		if (s[i] < '0' || s[i] > '9')
			return (-1);
		if (result > (2147483647 - (s[i] - '0')) / 10)
			return (-1);
		result = result * 10 + (s[i] - '0');
		i++;
	}
	return (result);
}

static int	parse_scheduler(char *arg, t_sim *sim)
{
	if (strcmp(arg, "fifo") == 0)
		sim->scheduler = SCHED_FIFO_MODE;
	else if (strcmp(arg, "edf") == 0)
		sim->scheduler = SCHED_EDF_MODE;
	else
		return (0);
	return (1);
}

static int	validate_args(t_sim *sim)
{
	if (sim->num_coders < 1 || sim->time_to_burnout <= 0
		|| sim->time_to_compile <= 0 || sim->time_to_debug <= 0
		|| sim->time_to_refactor <= 0 || sim->compiles_required < 1
		|| sim->dongle_cooldown < 0)
	{
		fprintf(stderr, "Error: invalid argument values\n");
		return (0);
	}
	return (1);
}

static int	parse_numeric_args(char **argv, long *vals)
{
	int	i;

	i = 0;
	while (i < 7)
	{
		vals[i] = safe_atoi(argv[i + 1]);
		if (vals[i] < 0)
		{
			fprintf(stderr, "Error: invalid integer: %s\n", argv[i + 1]);
			return (0);
		}
		i++;
	}
	return (1);
}

int	parse_args(int argc, char **argv, t_sim *sim)
{
	long	vals[7];

	if (argc != 9)
	{
		fprintf(stderr, "Usage: 8 arguments required\n");
		return (0);
	}
	if (!parse_numeric_args(argv, vals))
		return (0);
	sim->num_coders = (int)vals[0];
	sim->time_to_burnout = vals[1];
	sim->time_to_compile = vals[2];
	sim->time_to_debug = vals[3];
	sim->time_to_refactor = vals[4];
	sim->compiles_required = (int)vals[5];
	sim->dongle_cooldown = vals[6];
	if (!parse_scheduler(argv[8], sim))
	{
		fprintf(stderr, "Error: scheduler must be 'fifo' or 'edf'\n");
		return (0);
	}
	return (validate_args(sim));
}
