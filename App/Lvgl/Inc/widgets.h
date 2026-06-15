#ifndef WIDGETS_H
#define WIDGETS_H

#include "lvgl.h"
#include "src/misc/lv_types.h"
#include "com_widget.h"


#ifdef __cplusplus
extern "C" {
#endif

/* You can raise this if your product supports more channels later. */
#ifndef UI_MAX_CH
#define UI_MAX_CH 32
#endif

// #define MODE_MODE 0
// #define MODE_CH  0
#define MODE_SET    0

#define TBL_COLS 5

typedef enum {
    CH_F_ON = 0,
    CH_F_DELAY,
    CH_F_BLOCK,
    CH_F_TRG,
} ch_field_t;

#define ON_MIN      0
#define ON_MAX      999 // 9999에서 999로 줄임 (3자리로 표시하기 위해)
#define DELAY_MIN   0
#define DELAY_MAX   9999
#define BLOCK_MIN   0
#define BLOCK_MAX   9999

#define SLOT_MIN   0
#define SLOT_MAX   7
#define SLOT_CNT   (SLOT_MAX + 1)   // 8


typedef struct {
    lv_obj_t * btn;
    lv_obj_t * lbl;
    uint8_t    value;   // 0~255
} ip_cell_t;

typedef struct {
    lv_obj_t * scr;

    lv_obj_t * CH_panel_mask;
    lv_obj_t * CH_panel;
    lv_obj_t * CH_btn_close;
    lv_obj_t * focus_restore;

    lv_obj_t * header;
    lv_obj_t * body;
    lv_obj_t * footer;

    /* Footer/status labels */
    lv_obj_t * lbl_mode;
    lv_obj_t * lbl_mem;
    lv_obj_t * lbl_interlock;
    lv_obj_t * lbl_comm;

    lv_obj_t * int_str;
    lv_obj_t * int_end;

    /* Main action buttons (footer) */
    lv_obj_t * btn_start;
    lv_obj_t * btn_set;
    lv_obj_t * btn_save;
    lv_obj_t * btn_load;

    /* Table (grid) */
    lv_obj_t * tbl_root;
    lv_obj_t * tbl_hdr;
    lv_obj_t * tbl_body;

    /* Row containers (for encoder line-by-line focus) */
    lv_obj_t ** tbl_row;      /* [ch_count] */
    uint16_t   sel_row;       /* currently focused row (0-based) */

    /* Focusable cell buttons/labels (allocated at runtime) */
    lv_obj_t *** tbl_cell_btn; /* [ch_count][5] */
    lv_obj_t *** tbl_cell_lbl; /* [ch_count][5] */

    uint16_t   ch_count;       /* current channel count */
    // ch_data_t * ch_data;       /* array length ch_count */

    /* modal group */
    lv_group_t * ch_grp_prev;
    lv_group_t * ch_grp;
    lv_timer_t * ch_timer;

    /* value rows (On/Delay/Block/Trg) */
    lv_obj_t * ch_item_btn[4];
    lv_obj_t * ch_item_val[4];
    lv_obj_t * ch_title;     /* "CHxx" 표시용 라벨 */

    lv_obj_t * chk_save_all;    //체크박스 객체
    bool       save_all;

    lv_timer_t * hotkey_timer;  //글로벌 키 타이머

    /* MODE window */
    lv_obj_t * MODE_mask;
    lv_obj_t * MODE_panel;
    lv_obj_t * MODE_btn_close;

    lv_group_t * mode_grp;
    lv_group_t * mode_grp_prev;

    //SETTING window
    lv_obj_t * SETTING_mask;
    lv_obj_t * SETTING_panel;
    lv_obj_t * SETTING_btn_close;

    lv_group_t * grp_setting;   // 설정창 포커스 그룹(있으면)
    lv_group_t * grp_setting_prev;

    //INT window
    lv_obj_t * INT_mask;
    lv_obj_t * INT_panel;
    lv_obj_t * INT_btn_close;

    lv_group_t * INT_grp;
    lv_group_t * INT_grp_prev;

    //mem window
    lv_obj_t * MEM_mask;
    lv_obj_t * MEM_panel;
    lv_obj_t * MEM_btn_close;

    lv_group_t * MEM_grp;
    lv_group_t * MEM_grp_prev;

    lv_timer_t * mode_timer;   /* 필요 없으면 빼도 됨 */
    uint8_t seq_page;   // 0~PAGE_MAX-1 (Sequence 모드에서 현재 페이지)

    // ui_strobe_t 안에 추가(예시)
    // lv_obj_t * dd_baud;
    ip_cell_t ip_cell[4];
    lv_obj_t * ip_dot[3];   // optional (점 라벨 포인터 저장)
    lv_obj_t * btn_close;

    lv_obj_t * baud_btn[3];
    lv_obj_t * baud_lbl[3];
    uint8_t    baud_idx;     // 0.. 3 (0=9600, 1=19200, 2=57600, 3=115200)

    // lv_obj_t * tag_ip;   // IP tag container
    lv_obj_t * lbl_ip_info;
    lv_obj_t * lbl_slot_info;
    lv_obj_t * lbl_boot_info;

    lv_obj_t * int_btn_pick[5];
    lv_obj_t * int_btn_start;
    lv_obj_t * int_btn_end;
    // lv_obj_t * int_btn_repeat;  //repeat 버튼 추가

    uint8_t int_pick_target;   // 0=start, 1=end
    uint8_t int_start_value;   // 1/2/4/6/8
    uint8_t int_end_value;     // 1/2/4/6/8

    lv_obj_t * int_btn_selected;   // 마지막으로 선택된 INT 버튼
    uint8_t int_sel_idx;

    lv_obj_t * hold_msgbox;

    /* ========================================= */
    /* === [REPEAT window 추가 부분] 시작 === */
    /* ========================================= */
    lv_obj_t * repeat_mask;
    lv_obj_t * repeat_panel;
    lv_obj_t * repeat_btns[8]; // 8개 슬롯 버튼 저장용
    lv_group_t * repeat_grp;
    lv_group_t * repeat_grp_prev;
    /* ========================================= */

    lv_obj_t * lbl_repeat_info; // REPEAT 정보 라벨

} ui_strobe_t;



ui_strobe_t * widgets_create_strobe_screen(void);
void widgets_bind_encoder(ui_strobe_t * ui, lv_indev_t * indev_encoder);

/* Optional helpers */
void widgets_table_set_channel_count(ui_strobe_t * ui, uint16_t new_count);
void widgets_table_set_cell(ui_strobe_t * ui, uint16_t ch0, uint16_t col, const char * txt);
void table_format_cell(ui_strobe_t * ui, uint16_t row, uint16_t col);
void widgets_update_ip_label(ui_strobe_t * ui);

lv_obj_t * make_info_label(lv_obj_t * parent, const char * text);
lv_obj_t * make_btn(lv_obj_t * parent, const char * title, bool primary);

void widgets_table_refresh(ui_strobe_t * ui);

st_trig_con * get_trigger_con(void);    //트리거모드 구조체 얻어옴.
st_seq_con * get_sequence_con(void);    //시퀀스모드 구조체 얻어옴.


#ifdef __cplusplus
}
#endif

#endif /* WIDGETS_H */
