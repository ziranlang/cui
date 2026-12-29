#ifndef ZIRAN_CUI_CHANGES_H
#define ZIRAN_CUI_CHANGES_H

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

/* Several host edits can arrive before a draw. The common case fits in the
   surface. Larger batches use linear probing with the already hashed CUI IDs.
   Entries are only removed together, so no tombstones are needed. */
typedef struct {
  char *text;
  uint32_t id;
  int anchor, caret;
  bool activated, present;
} CuiChange;

typedef struct {
  CuiChange local[4], *heap;
  size_t capacity, count;
} CuiChanges;

static inline CuiChange *zx_cui_slot(CuiChange *table, size_t capacity, uint32_t id) {
  size_t i = id & (capacity - 1);
  while (table[i].present && table[i].id != id) {
    i = (i + 1) & (capacity - 1);
  }
  return table + i;
}

/* Returned pointers are valid until the next insertion or clear. */
static inline CuiChange *zx_cui_change(CuiChanges *changes, uint32_t id, bool create) {
  CuiChange *table = changes->heap;
  size_t capacity = changes->capacity;
  CuiChange *slot = NULL;
  if (!table) {
    /* Avoid a loop and its exit branch for each field in the form. */
    size_t n = changes->count;
    if (n && changes->local[0].id == id) {
      return changes->local;
    }
    if (n > 1 && changes->local[1].id == id) {
      return changes->local + 1;
    }
    if (n > 2 && changes->local[2].id == id) {
      return changes->local + 2;
    }
    if (n > 3 && changes->local[3].id == id) {
      return changes->local + 3;
    }
    if (!create) {
      return NULL;
    }
    if (changes->count < 4) {
      slot = &changes->local[changes->count];
    }
  } else {
    slot = zx_cui_slot(table, capacity, id);
    if (slot->present) {
      return slot;
    }
    if (!create) {
      return NULL;
    }
    if (changes->count >= capacity / 2) {
      slot = NULL;
    }
  }
  if (!slot) {
    if (capacity > SIZE_MAX / 2 / sizeof *table) {
      return NULL;
    }
    size_t next = capacity ? 2 * capacity : 16;
    CuiChange *larger = calloc(next, sizeof *larger);
    if (!larger) {
      return NULL;
    }
    const CuiChange *old = table ? table : changes->local;
    for (size_t i = 0; i < (table ? capacity : changes->count); i++) {
      if (old[i].present) {
        *zx_cui_slot(larger, next, old[i].id) = old[i];
      }
    }
    free(table);
    changes->heap = larger;
    changes->capacity = next;
    slot = zx_cui_slot(larger, next, id);
  }
  *slot = (CuiChange){.id = id, .anchor = -1, .caret = -1, .present = true};
  changes->count++;
  return slot;
}

static inline void zx_cui_changes_clear(CuiChanges *changes) {
  if (!changes->count) {
    return;
  }
  CuiChange *table = changes->heap ? changes->heap : changes->local;
  size_t capacity = changes->heap ? changes->capacity : changes->count;
  for (size_t i = 0; i < capacity; i++) {
    if (table[i].text) {
      free(table[i].text);
    }
  }
  if (changes->heap) {
    free(changes->heap);
    changes->heap = NULL;
    changes->capacity = 0;
  }
  changes->count = 0;
}
#endif
