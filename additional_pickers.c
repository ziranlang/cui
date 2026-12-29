/* The module already supplies calendar arithmetic, range selection and time
   entry. Keep their public names unique while importing the other pickers. */
#define cui_date_to_days cui__original_date_to_days
#define cui_date_from_days cui__original_date_from_days
#define cui_range_calendar cui__original_range_calendar
#define cui_date_range_picker_ex cui__original_date_range_picker_ex
#define cui_time_picker_ex cui__original_time_picker_ex
#include "upstream/src/cui_pickers.c"
