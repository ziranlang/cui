#ifndef ZIRAN_CUI_SELECTION_H
#define ZIRAN_CUI_SELECTION_H

#include <stdint.h>
#include <string.h>

/* Host offsets count UTF-16 units. Skip complete ASCII words without reading
   past the field, then consume one whole UTF-8 scalar at a time. A host
   offset between surrogate halves rounds forward, as in the editor. */
static inline int zx_cui_byte_offset(const char *text, int size, int units) {
  int pos = 0;
  while (pos < size && units > 0) {
    if (size - pos >= 8 && units >= 8) {
      uint64_t word;
      memcpy(&word, text + pos, sizeof word);
      if (!(word & UINT64_C(0x8080808080808080))) {
        pos += 8;
        units -= 8;
        continue;
      }
    }
    units -= (unsigned char)text[pos] >= 0xf0 ? 2 : 1;
    pos++;
    while (pos < size && ((unsigned char)text[pos] & 0xc0) == 0x80) {
      pos++;
    }
  }
  return pos;
}
#endif
