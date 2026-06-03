#include "com_widget.h"
#include "widgets.h"
#include "ch_win.h"

void mode_mem_btn_event_cb(lv_event_t * e);
void Mem_window_open(ui_strobe_t * ui);
void Mem_mask_event_cb(lv_event_t * e);
void Mem_window_close(ui_strobe_t * ui);
void mem_close_event_cb(lv_event_t * e);
void mem_btn_event_cb(lv_event_t * e);
void mem_btn_event_savecb(lv_event_t * e);
void mem_btn_event_bootcb(lv_event_t * e);