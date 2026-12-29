#ifndef ZIRAN_CUI_SELECTION_H
#define ZIRAN_CUI_SELECTION_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* A UTF-8 continuation contributes zero UTF-16 units, a four-byte lead
   contributes two, and every other lead contributes one. Sum eight lanes
   without carry. Only the high bit of each lane survives the shifts. */
static inline uint64_t zx_cui_lanes(uint64_t word) {
  const uint64_t high = UINT64_C(0x8080808080808080);
  uint64_t continuation = word & ~(word << 1) & high;
  uint64_t pair = word & (word << 1) & (word << 2) & (word << 3) & high;
  return ((high ^ continuation) >> 7) + (pair >> 7);
}

static inline int zx_cui_sum(uint64_t lanes) {
  return (int)((lanes * UINT64_C(0x0101010101010101)) >> 56);
}

/* Accumulate 32 bytes before reducing the lanes. A block can end partway
   through a character because only its lead byte carries the unit count. */
static inline int zx_cui_block_units(const char *text) {
  uint64_t words[4];
  memcpy(words, text, sizeof words);
  if (!((words[0] | words[1] | words[2] | words[3]) & UINT64_C(0x8080808080808080))) {
    return 32;
  }
  return zx_cui_sum(zx_cui_lanes(words[0]) + zx_cui_lanes(words[1]) +
                    zx_cui_lanes(words[2]) + zx_cui_lanes(words[3]));
}

static inline int zx_cui_caret_position(const char *text, int bytes) {
  int units = 0, i = 0;
  while (bytes - i >= 32) {
    units += zx_cui_block_units(text + i);
    i += 32;
  }
  while (bytes - i >= 8) {
    uint64_t word;
    memcpy(&word, text + i, sizeof word);
    units += zx_cui_sum(zx_cui_lanes(word));
    i += 8;
  }
  for (; i < bytes; i++) {
    unsigned char ch = text[i];
    if ((ch & 0xc0) != 0x80) {
      units += ch >= 0xf0 ? 2 : 1;
    }
  }
  return units;
}

/* Advance both endpoints in logical order. Preserve a negative remainder
   when an offset splits a surrogate pair so the next endpoint still maps
   to its absolute position. UTF-8 input is the host's complete value. */
static inline int zx_cui_advance(const char *text, int size, int pos, int *remaining) {
  int units = *remaining;
  while (size - pos >= 32 && units >= 33) {
    units -= zx_cui_block_units(text + pos);
    pos += 32;
  }
  while (size - pos >= 8 && units >= 8) {
    uint64_t word;
    memcpy(&word, text + pos, sizeof word);
    if (!(word & UINT64_C(0x8080808080808080))) {
      units -= 8;
    } else {
      // A four-byte lead at the end can bring the total to nine.
      if (units == 8) {
        break;
      }
      units -= zx_cui_sum(zx_cui_lanes(word));
    }
    pos += 8;
  }
  while (pos < size && ((unsigned char)text[pos] & 0xc0) == 0x80) {
    pos++;
  }
  while (pos < size && units > 0) {
    units -= (unsigned char)text[pos] >= 0xf0 ? 2 : 1;
    pos++;
    while (pos < size && ((unsigned char)text[pos] & 0xc0) == 0x80) {
      pos++;
    }
  }
  *remaining = units;
  return pos;
}

static inline int zx_cui_byte_offset(const char *text, int size, int units) {
  return zx_cui_advance(text, size, 0, &units);
}

static inline void zx_cui_selection(const char *text, int size, int anchor, int caret,
                                    int *start, int *end) {
  if (caret < 0) {
    *end = size;
    *start = anchor < 0 ? size : zx_cui_byte_offset(text, size, anchor);
    return;
  }
  if (anchor < 0) {
    anchor = caret;
  }
  bool reverse = anchor > caret;
  int low = reverse ? caret : anchor, high = reverse ? anchor : caret;
  int units = low;
  int first = zx_cui_advance(text, size, 0, &units);
  units += high - low;
  int last = units > 0 ? zx_cui_advance(text, size, first, &units) : first;
  *start = reverse ? last : first;
  *end = reverse ? first : last;
}
#endif
