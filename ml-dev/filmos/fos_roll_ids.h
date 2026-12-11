/* The three-digit roll identifier is shared by logs, prints and contact
 * sheets. A bitmap covers the entire on-card namespace in 125 bytes. */
#ifndef FOS_ROLL_IDS_H
#define FOS_ROLL_IDS_H
#include "fos.h"

struct fos_roll_ids { uint8_t bits[125]; };

static inline void fos_roll_mark(struct fos_roll_ids *ids, int n)
{
    ids->bits[n / 8] |= 1u << (n % 8);
}

static inline int fos_roll_used(const struct fos_roll_ids *ids, int n)
{
    return ids->bits[n / 8] & (1u << (n % 8));
}

#endif
