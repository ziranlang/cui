/* Keep the module's keyboard and focus behavior in actions.c. Import the
   other controls from the pinned translation unit without modifying it. */
#define cui_toggle_group_ex cui__original_toggle_group_ex
#define cui_confirm_button_ex cui__original_confirm_button_ex
#include "upstream/src/cui_actions.c"
