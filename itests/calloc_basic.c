/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   calloc_basic.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: frthierr <frthierr@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/12/05 09:10:00 by frthierr          #+#    #+#             */
/*   Updated: 2025/12/05 09:10:00 by frthierr         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "heap/heap.h" // TINY_BIN_SIZE, SMALL_BIN_SIZE

static int all_zero(const unsigned char *p, size_t n) {
    for (size_t i = 0; i < n; i++)
        if (p[i] != 0)
            return 0;
    return 1;
}

/* A block recycled from a slab keeps its old contents: main's own mmap pages
 * are zero-filled, but the allocator does not clear a block on free. So the
 * reuse case below is the one that actually holds calloc to its contract. */
static int check_class(const char *label, size_t n) {
    unsigned char *a = calloc(n, 1);
    if (!a) { fprintf(stderr, "calloc %s failed\n", label); return 1; }
    if (!all_zero(a, n)) { fprintf(stderr, "calloc %s not zeroed\n", label); return 1; }

    memset(a, 0xAB, n);
    free(a);

    unsigned char *b = calloc(n, 1);
    if (!b) { fprintf(stderr, "calloc %s reuse failed\n", label); return 1; }
    if (!all_zero(b, n)) {
        fprintf(stderr, "calloc %s not zeroed on reuse\n", label);
        return 1;
    }
    free(b);
    return 0;
}

int main(void) {
    if (check_class("tiny", TINY_BIN_SIZE))
        return 1;
    if (check_class("small", SMALL_BIN_SIZE))
        return 1;
    if (check_class("large", SMALL_BIN_SIZE + 65536))
        return 1;

    /* Zero elements is a valid request. */
    void *z = calloc(0, 0);
    free(z);

    /* nmemb * size must not wrap: this product would otherwise be 4 bytes. */
    errno = 0;
    void *ov = calloc(SIZE_MAX / 2 + 2, 2);
    if (ov) {
        fprintf(stderr, "calloc overflow not detected\n");
        free(ov);
        return 1;
    }
    if (errno != ENOMEM) {
        fprintf(stderr, "calloc overflow errno not ENOMEM (%d)\n", errno);
        return 1;
    }

    puts("calloc_basic: OK");
    return 0;
}
