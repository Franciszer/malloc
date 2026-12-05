/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   malloc.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frthierr <frthierr@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/09/20 16:17:02 by frthierr          #+#    #+#             */
/*   Updated: 2025/09/29 17:15:19 by frthierr         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "malloc.h"
#include "heap/heap.h"
#include <stdint.h>

/* Public API just forwards to heap. These must be exported symbols. */
void free(void* ptr)
{
	ft_heap_free(ptr);
}

void* malloc(size_t size)
{
	void* p = ft_heap_malloc(size);
	if (!p && size)
		errno = ENOMEM;
	return p;
}

/* calloc: zero-filled allocation. Blocks recycled from a slab are NOT zeroed
 * by the allocator (only fresh mmap pages are), so the clearing is explicit. */
void* calloc(size_t nmemb, size_t size)
{
	size_t			total;
	size_t			i;
	void*			p;
	unsigned char*	b;

	if (nmemb && size > SIZE_MAX / nmemb)
	{
		errno = ENOMEM;
		return NULL;
	}
	total = nmemb * size;
	p = malloc(total);
	if (!p)
		return NULL;
	b = (unsigned char*)p;
	i = 0;
	while (i < total)
	{
		b[i] = 0;
		i++;
	}
	return p;
}

void* realloc(void* ptr, size_t size)
{
	void* np = ft_heap_realloc(ptr, size);
	if (!np && size)
		errno = ENOMEM;
	return np;
}

void show_alloc_mem()
{
	ft_heap_show_alloc_mem();
}
