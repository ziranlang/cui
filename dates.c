#include "cui/cui.h"
#include <limits.h>
#include <stdint.h>

/* Start each year in March so that the extra day ends the year. The
   Gregorian cycle starting on 2000-03-01 starts 11017 days after epoch. */
static int64_t cycle(int64_t n, int period) {
  return n / period - (n % period < 0);
}

int cui_date_to_days(cui_date d) {
  if (d.month < 1 || d.month > 12 || d.day < 1 || d.day > 31) {
    return 0;
  }
  int m = d.month < 3 ? d.month + 9 : d.month - 3;
  int64_t years = (int64_t)d.year - 2000 - (m >= 10);
  int64_t era = cycle(years, 400);
  int y = (int)(years - era * 400);
  int start = (153 * m + 2) / 5;
  int length = m == 11 ? 28 + (y % 4 == 3 && (y % 100 != 99 || y == 399))
                       : (153 * (m + 1) + 2) / 5 - start;
  if (d.day > length) {
    return 0;
  }
  int64_t days = 11017 + era * 146097 + y * 365 + y / 4 - y / 100 + start + d.day - 1;
  return days < INT_MIN ? INT_MIN : days > INT_MAX ? INT_MAX : (int)days;
}

cui_date cui_date_from_days(int days) {
  int64_t offset = (int64_t)days - 11017;
  int64_t era = cycle(offset, 146097);
  int n = (int)(offset - era * 146097);
  /* The final leap day still belongs to the fourth century/year. */
  int centuries = n == 146096 ? 3 : n / 36524;
  n -= centuries * 36524;
  int groups = n / 1461;
  n %= 1461;
  int years = n == 1460 ? 3 : n / 365;
  n -= years * 365;
  int m = (5 * n + 2) / 153;
  int y = 2000 + (int)era * 400 + centuries * 100 + groups * 4 + years;
  return (cui_date){y + (m >= 10), m < 10 ? m + 3 : m - 9, n - (153 * m + 2) / 5 + 1};
}
