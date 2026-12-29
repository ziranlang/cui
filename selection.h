#ifndef ZIRAN_CUI_SELECTION_H
#define ZIRAN_CUI_SELECTION_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* A fixed trip count lets C compilers vectorize the byte classification.
   A valid 64-byte slice contributes at most 65 units, including a
   possible four-byte lead at its last byte. */
static inline int zx_cui_chunk_units(const char *text) {
  unsigned char total = 0;
  for (int i = 0; i < 64; i++) {
    unsigned char ch = (unsigned char)text[i];
    total += (unsigned char)((ch & 0xc0) != 0x80) + (unsigned char)(ch >= 0xf0);
  }
  return total;
}

static inline int zx_cui_caret_position(const char *text, int bytes) {
  int units = 0, i = 0;
  while (bytes - i >= 64) {
    units += zx_cui_chunk_units(text + i);
    i += 64;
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
  while (size - pos >= 64 && units >= 65) {
    units -= zx_cui_chunk_units(text + pos);
    pos += 64;
  }
  while (size - pos >= 8 && units >= 8) {
    uint64_t word;
    memcpy(&word, text + pos, sizeof word);
    if (!(word & UINT64_C(0x8080808080808080))) {
      units -= 8;
    } else {
      break;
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
