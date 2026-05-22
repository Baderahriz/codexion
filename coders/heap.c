/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   heap.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: bahriz <marvin@42.fr>                      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/05/09 20:50:46 by bahriz            #+#    #+#             */
/*   Updated: 2026/05/09 20:50:49 by bahriz           ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	bubble_up(t_dongle *dongle, int i, int scheduler)
{
	int	parent;

	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (waiter_compare(&dongle->queue[i], &dongle->queue[parent],
				scheduler) < 0)
		{
			waiter_swap(&dongle->queue[i], &dongle->queue[parent]);
			i = parent;
		}
		else
			break ;
	}
}

void	heap_insert(t_dongle *dongle, t_waiter w, int scheduler)
{
	dongle->queue[dongle->queue_size] = w;
	dongle->queue_size++;
	bubble_up(dongle, dongle->queue_size - 1, scheduler);
}

void	heap_extract_min(t_dongle *dongle)
{
	if (dongle->queue_size == 0)
		return ;
	dongle->queue[0] = dongle->queue[dongle->queue_size - 1];
	dongle->queue_size--;
}

int	heap_peek_coder_id(t_dongle *dongle)
{
	if (dongle->queue_size == 0)
		return (-1);
	return (dongle->queue[0].coder_id);
}
