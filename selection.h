#ifndef ZIRAN_CUI_SELECTION_H
#define ZIRAN_CUI_SELECTION_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#if defined(__SSE2__) && defined(__has_include)
#if __has_include(<emmintrin.h>)
#include <emmintrin.h>
#define ZX_CUI_SSE2 1
#endif
#endif

#if !defined(ZX_CUI_SSE2) && !defined(__ARM_NEON)
static inline uint64_t zx_cui_word_units(uint64_t x) {
  const uint64_t high = UINT64_C(0x8080808080808080);
  uint64_t pair = x & (x << 1);
  return (((~x | (x << 1)) & high) >> 7) + ((pair & (pair << 2) & high) >> 7);
}
#endif

/* Continuation bytes (10xxxxxx) contribute zero UTF-16 units, four-byte
   leads (1111xxxx) contribute two. A scalar split across chunks is counted
   entirely at its lead byte. */
static inline int zx_cui_chunk_units(const char *text) {
#ifdef ZX_CUI_SSE2
  __m128i counts = _mm_set1_epi8(4);
  for (int i = 0; i < 64; i += 16) {
    __m128i x = _mm_loadu_si128((const __m128i *)(text + i));
    __m128i continuation = _mm_cmplt_epi8(x, _mm_set1_epi8(-64));
    __m128i lead =
        _mm_cmpeq_epi8(_mm_and_si128(x, _mm_set1_epi8(-16)), _mm_set1_epi8(-16));
    counts = _mm_add_epi8(counts, _mm_sub_epi8(continuation, lead));
  }
  __m128i sums = _mm_sad_epu8(counts, _mm_setzero_si128());
  return _mm_cvtsi128_si32(_mm_add_epi64(sums, _mm_srli_si128(sums, 8)));
#elif defined(__ARM_NEON)
  /* Keep the fixed byte reduction for vectorizing targets. */
  unsigned char total = 0;
  for (int i = 0; i < 64; i++) {
    unsigned char ch = (unsigned char)text[i];
    total += (unsigned char)((ch & 0xc0) != 0x80) + (unsigned char)(ch >= 0xf0);
  }
  return total;
#else
  const uint64_t high = UINT64_C(0x8080808080808080);
  uint64_t words[8];
  memcpy(words, text, sizeof words);
  uint64_t combined = (words[0] | words[1]) | (words[2] | words[3]) |
                      (words[4] | words[5]) | (words[6] | words[7]);
  if (!(combined & high)) {
    return 64;
  }
  /* Constant indices let the compiler keep the eight words in registers. */
  uint64_t counts = (zx_cui_word_units(words[0]) + zx_cui_word_units(words[1])) +
                    (zx_cui_word_units(words[2]) + zx_cui_word_units(words[3])) +
                    (zx_cui_word_units(words[4]) + zx_cui_word_units(words[5])) +
                    (zx_cui_word_units(words[6]) + zx_cui_word_units(words[7]));
  /* Each lane holds at most 16. Sum the eight lanes without carry. */
  return (int)((counts * UINT64_C(0x0101010101010101)) >> 56);
#endif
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
