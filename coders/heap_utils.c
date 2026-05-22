/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap_utils.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bahriz <marvin@42.fr>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 20:51:48 by bahriz            #+#    #+#             */
/*   Updated: 2026/05/09 20:51:50 by bahriz           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */
#include "codexion.h"

int	waiter_compare(t_waiter *a, t_waiter *b, int scheduler)
{
	if (scheduler == SCHED_EDF_MODE)
	{
		if (a->deadline != b->deadline)
			return ((int)(a->deadline - b->deadline));
		return ((int)(a->arrival_time - b->arrival_time));
	}
	return ((int)(a->arrival_time - b->arrival_time));
}

void	waiter_swap(t_waiter *a, t_waiter *b)
{
	t_waiter	tmp;

	tmp = *a;
	*a = *b;
	*b = tmp;
}
