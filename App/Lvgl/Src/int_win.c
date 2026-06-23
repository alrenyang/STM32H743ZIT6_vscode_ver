#include "int_win.h"
#include <stdint.h>

static void repeat_slot_btn_event_cb(lv_event_t * e);

static const uint8_t s_int_tbl[5] = {1,2,4,6,8};

static int int_val_to_idx(uint8_t v)
{
    for(int i = 0; i < 5; i++) {
        if(s_int_tbl[i] == v) return i;
    }
    return 0;
}

static uint8_t int_idx_wrap(int idx)
{
    while(idx < 0) idx += 5;
    while(idx >= 5) idx -= 5;
    return (uint8_t)idx;
}

void mode_int_btn_event_cb(lv_event_t * e)
{
    ui_strobe_t * ui = (ui_strobe_t *)lv_event_get_user_data(e);
    if(!ui) return;

    Int_window_open(ui);
}


void int_target_btn_event_cb(lv_event_t * e)
{
    ui_strobe_t * ui = (ui_strobe_t *)lv_event_get_user_data(e);
    if(!ui) return;

    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * btn = lv_event_get_target(e);

    uint8_t is_start = (btn == ui->int_btn_start);
    uint8_t is_end   = (btn == ui->int_btn_end);
    if(!is_start && !is_end) return;

    if(code == LV_EVENT_FOCUSED) {
        ui->int_pick_target = is_start ? 0 : 1;
        return;
    }

    if(code == LV_EVENT_CLICKED) {
        ui->int_pick_target = is_start ? 0 : 1;

        if(ui->INT_grp) {
            bool ed = lv_group_get_editing(ui->INT_grp);

            /* 클릭할 때마다 editing 토글 */
            lv_group_set_editing(ui->INT_grp, !ed);

            /* 잔류 입력 제거(선택) */
            lv_indev_t * enc = lv_port_indev_get_encoder();
            if(enc) lv_indev_wait_release(enc);
        }

        return;
    }

    if(code == LV_EVENT_KEY) {
        uint32_t key = lv_event_get_key(e);

        if(key == LV_KEY_ENTER) {
            if(ui->INT_grp) {
                bool ed = lv_group_get_editing(ui->INT_grp);
                lv_group_set_editing(ui->INT_grp, !ed);
            }
            return;
        }

        int step = 0;
        if(key == LV_KEY_LEFT || key == LV_KEY_PREV) step = -1;
        else if(key == LV_KEY_RIGHT || key == LV_KEY_NEXT) step = +1;
        else return;

        uint8_t cur = is_start ? ui->int_start_value : ui->int_end_value;
        int idx = int_val_to_idx(cur);
        idx = (int)int_idx_wrap(idx + step);
        uint8_t nv = s_int_tbl[idx];

        if(is_start) {
            ui->int_start_value = nv;
            if(ui->int_start_value > ui->int_end_value) ui->int_end_value = ui->int_start_value;
        } else {
            ui->int_end_value = nv;
            if(ui->int_end_value < ui->int_start_value) ui->int_start_value = ui->int_end_value;
        }

        int_set_btn_text(ui->int_btn_start, ui->int_start_value);
        int_set_btn_text(ui->int_btn_end,   ui->int_end_value);

        g_seq_con.start_page = ui->int_start_value;
        g_seq_con.end_page   = ui->int_end_value;

        /* START / END 라벨 갱신 */
        if(ui->int_str) {
            char buf[16];
            lv_snprintf(buf, sizeof(buf), "START:%u", (unsigned)ui->int_start_value);
            lv_label_set_text(ui->int_str, buf);
        }

        if(ui->int_end) {
            char buf[16];
            lv_snprintf(buf, sizeof(buf), "END:%u", (unsigned)ui->int_end_value);
            lv_label_set_text(ui->int_end, buf);
        }

        return;
    }
}


void Int_window_close(ui_strobe_t * ui)
{
    if(!ui) return;

    /* ========================================================= */
    /* ★ 버그 수정: INT 창이 닫힐 때, 자식격인 REPEAT 창도 강제 종료 */
    /* ========================================================= */
    if(ui->repeat_mask) {
        /* REPEAT 그룹 해제 */
        if(ui->repeat_grp) {
            lv_group_del(ui->repeat_grp);
            ui->repeat_grp = NULL;
        }
        /* REPEAT 마스크(창) 해제 */
        lv_obj_del(ui->repeat_mask);
        ui->repeat_mask = NULL;
        ui->repeat_panel = NULL;
        ui->repeat_grp_prev = NULL;
    }
    /* ========================================================= */

    // if(ui->INT_timer) lv_timer_pause(ui->INT_timer);    
    lv_indev_t * enc = lv_port_indev_get_encoder();
    lv_indev_t * kp  = lv_port_indev_get_keypad();

    /* 이전 엔코더 그룹(s_group 등)으로 포커스 원상복구 */
    lv_group_t * back = ui->INT_grp_prev ? ui->INT_grp_prev : s_group;
    if(enc) lv_indev_set_group(enc, back);
    if(kp)  lv_indev_set_group(kp,  back);

    /* INT 그룹 해제 */
    if(ui->INT_grp) {
        lv_group_del(ui->INT_grp);
        ui->INT_grp = NULL;
    }
    ui->INT_grp_prev = NULL;
    
    /* INT 마스크 해제 */
    if(ui->INT_mask) {
        lv_obj_del(ui->INT_mask);
        ui->INT_mask = NULL;
    }

    ui->INT_panel = NULL;
    ui->INT_btn_close = NULL;

    eeprom_save_sys();
}

void Int_mask_event_cb(lv_event_t * e)
{
    ui_strobe_t * ui = (ui_strobe_t *)lv_event_get_user_data(e);
    if(!ui) return;

    if(lv_event_get_target(e) != ui->INT_mask) return;
    Int_window_close(ui);
}

void Int_window_open(ui_strobe_t * ui)
{
    if(!ui) return;
    if(ui->INT_mask) return;

    lv_obj_t * scr = lv_screen_active();

    /* ================= Mask ================= */
    ui->INT_mask = lv_obj_create(scr);
    lv_obj_remove_style_all(ui->INT_mask);
    lv_obj_set_size(ui->INT_mask, DISP_W, DISP_H);
    lv_obj_set_pos(ui->INT_mask, 0, 0);
    lv_obj_set_style_bg_opa(ui->INT_mask, LV_OPA_80, 0);
    lv_obj_set_style_bg_color(ui->INT_mask, lv_color_black(), 0);
    lv_obj_add_flag(ui->INT_mask, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(ui->INT_mask, Int_mask_event_cb, LV_EVENT_CLICKED, ui);

    ui_styles_init_set_btn();
    lv_obj_clear_flag(ui->INT_mask, LV_OBJ_FLAG_SCROLLABLE);

    /* ================= Panel ================= */
    const lv_coord_t pw = (DISP_W * 8) / 9;
    const lv_coord_t ph = (DISP_H * 5) / 6;

    ui->INT_panel = lv_obj_create(ui->INT_mask);
    lv_obj_remove_style_all(ui->INT_panel);
    lv_obj_set_size(ui->INT_panel, pw, ph);
    lv_obj_center(ui->INT_panel);

    lv_obj_set_style_bg_opa(ui->INT_panel, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(ui->INT_panel, lv_color_hex(0x0B1118), 0);
    lv_obj_set_style_radius(ui->INT_panel, 10, 0);
    lv_obj_set_style_border_width(ui->INT_panel, 2, 0);
    lv_obj_set_style_border_color(ui->INT_panel, lv_color_hex(0x2DE0C7), 0);
    lv_obj_set_style_pad_all(ui->INT_panel, 12, 0);
    lv_obj_set_style_pad_row(ui->INT_panel, 8, 0);

    lv_obj_set_flex_flow(ui->INT_panel, LV_FLEX_FLOW_COLUMN);
    lv_obj_clear_flag(ui->INT_panel, LV_OBJ_FLAG_EVENT_BUBBLE);
    lv_obj_clear_flag(ui->INT_panel, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_align(ui->INT_panel, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    /* ================= Title ================= */
    lv_obj_t * title = lv_label_create(ui->INT_panel);
    lv_label_set_text(title, "INTER & REPEAT"); // 기능이 통합되었으므로 타이틀 변경
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);

    /* ================= Content ================= */
    lv_obj_t * content = lv_obj_create(ui->INT_panel);
    lv_obj_remove_style_all(content);
    lv_obj_set_width(content, LV_PCT(100));
    lv_obj_set_flex_grow(content, 1);
    lv_obj_set_style_bg_opa(content, LV_OPA_TRANSP, 0);

    lv_obj_set_layout(content, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(content, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(content, 10, 0);     
    lv_obj_set_style_pad_all(content, 0, 0);
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);

    /* ================= Row 1: Interlock Buttons ================= */
    lv_obj_t * row_btns = lv_obj_create(content);
    lv_obj_remove_style_all(row_btns);
    lv_obj_set_width(row_btns, LV_PCT(100));
    lv_obj_set_height(row_btns, 28); 
    lv_obj_set_style_bg_opa(row_btns, LV_OPA_TRANSP, 0);

    lv_obj_set_layout(row_btns, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(row_btns, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row_btns, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row_btns, 4, 0); 

    /* --- [추가됨] PAGE 라벨 생성 --- */
    lv_obj_t * lbl_page = lv_label_create(row_btns);
    lv_label_set_text(lbl_page, "PAGE"); // "PAGE"로 대문자 표기 시 START/END와 통일감이 좋습니다.
    lv_obj_set_style_text_color(lbl_page, lv_color_white(), 0);
    lv_obj_set_style_text_font(lbl_page, &lv_font_montserrat_12, 0); // START/END 라벨과 폰트 크기 맞춤

    lv_obj_t * btn_interlock = mode_make_btn(row_btns, "1");
    lv_obj_set_size(btn_interlock, 45, 25); 
    lv_obj_add_style(btn_interlock, &g_st_set_btn, 0);
    lv_obj_add_style(btn_interlock, &g_st_set_btn_focus, LV_STATE_FOCUSED);
    lv_obj_add_style(btn_interlock, &g_st_set_btn_focus, LV_STATE_EDITED); 

    if(ui->int_sel_idx != 1 && ui->int_sel_idx != 2 && 
       ui->int_sel_idx != 4 && ui->int_sel_idx != 8 && ui->int_sel_idx != 16){
        ui->int_sel_idx = 1;
    }
    int_set_btn_text(btn_interlock, ui->int_sel_idx);
    lv_obj_add_event_cb(btn_interlock, int_single_btn_event_cb, LV_EVENT_ALL, ui);

    /* ================= Row 2: START + END ================= */
    lv_obj_t * row_se = lv_obj_create(content);
    lv_obj_remove_style_all(row_se);
    lv_obj_set_width(row_se, LV_PCT(100));
    lv_obj_set_height(row_se, 34);
    lv_obj_set_style_bg_opa(row_se, LV_OPA_TRANSP, 0);

    lv_obj_set_layout(row_se, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(row_se, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row_se, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    /* 왼쪽: START */
    lv_obj_t * left = lv_obj_create(row_se);
    lv_obj_remove_style_all(left);
    lv_obj_set_layout(left, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(left, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(left, 4, 0);

    lv_obj_t * lbl_s = lv_label_create(left);
    lv_label_set_text(lbl_s, "START");
    lv_obj_set_style_text_color(lbl_s, lv_color_white(), 0);
    lv_obj_set_style_text_font(lbl_s, &lv_font_montserrat_12, 0); 

    ui->int_btn_start = mode_make_btn(left, "1");
    uint8_t start = g_seq_con.start_page;
    if(start == 0 || start > 8) start = 1;
    ui->int_start_value = start;
    int_set_btn_text(ui->int_btn_start, start);
    lv_obj_set_size(ui->int_btn_start, 45, 25);
    lv_obj_add_style(ui->int_btn_start, &g_st_set_btn, 0);
    lv_obj_add_style(ui->int_btn_start, &g_st_set_btn_focus, LV_STATE_FOCUSED);
    lv_obj_add_style(ui->int_btn_start, &g_st_set_btn_focus, LV_STATE_PRESSED);
    lv_obj_add_event_cb(ui->int_btn_start, int_target_btn_event_cb, LV_EVENT_ALL, ui);

    /* 오른쪽: END */
    lv_obj_t * right = lv_obj_create(row_se);
    lv_obj_remove_style_all(right);
    lv_obj_set_layout(right, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(right, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(right, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(right, 4, 0);

    lv_obj_t * lbl_e = lv_label_create(right);
    lv_label_set_text(lbl_e, "END");
    lv_obj_set_style_text_color(lbl_e, lv_color_white(), 0);
    lv_obj_set_style_text_font(lbl_e, &lv_font_montserrat_12, 0); 

    ui->int_btn_end = mode_make_btn(right, "8");
    uint8_t end = g_seq_con.end_page;
    if(end == 0 || end > 8) end = 8;
    ui->int_end_value = end;
    int_set_btn_text(ui->int_btn_end, end);
    lv_obj_set_size(ui->int_btn_end, 45, 25); // START와 동일하게 축소
    lv_obj_add_style(ui->int_btn_end, &g_st_set_btn, 0);
    lv_obj_add_style(ui->int_btn_end, &g_st_set_btn_focus, LV_STATE_FOCUSED);
    lv_obj_add_style(ui->int_btn_end, &g_st_set_btn_focus, LV_STATE_PRESSED);
    lv_obj_add_event_cb(ui->int_btn_end, int_target_btn_event_cb, LV_EVENT_ALL, ui);

    ui->int_pick_target = 0; 
    int_set_btn_text(ui->int_btn_start, ui->int_start_value);
    int_set_btn_text(ui->int_btn_end,   ui->int_end_value);

    /* ================= Row 3: REPEAT 8 Slots (1~8) 새로 추가된 부분 ================= */
    lv_obj_t * grid_cont = lv_obj_create(content);
    lv_obj_remove_style_all(grid_cont);
    lv_obj_set_width(grid_cont, LV_PCT(100));
    lv_obj_set_height(grid_cont, LV_SIZE_CONTENT); // 내부 콘텐츠 크기에 맞춤
    lv_obj_set_style_bg_opa(grid_cont, LV_OPA_TRANSP, 0);
    
    lv_obj_set_layout(grid_cont, LV_LAYOUT_FLEX);
    // 좁은 간격으로 가로 배치, 넘치면 다음줄로 가도록 WRAP 설정
    lv_obj_set_flex_flow(grid_cont, LV_FLEX_FLOW_ROW_WRAP); 
    // 좌우 끝으로 퍼지게 하거나 중앙 정렬. 여기서는 SPACE_BETWEEN으로 꽉 채웁니다.
    lv_obj_set_flex_align(grid_cont, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(grid_cont, 6, 0); // 위아래 간격
    lv_obj_set_style_pad_column(grid_cont, 2, 0); // 버튼 사이 최소 간격

    for(int i = 0; i < 8; i++) {
        /* 열(Col) 생성: 위에 라벨, 아래에 버튼 */
        lv_obj_t * col = lv_obj_create(grid_cont);
        lv_obj_remove_style_all(col);
        lv_obj_set_size(col, 34, 50); // 아주 좁게 설정하여 8개가 쏙 들어가도록 함
        lv_obj_set_layout(col, LV_LAYOUT_FLEX);
        lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(col, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_row(col, 4, 0); // 라벨과 버튼 사이 간격

        /* 상단 번호 라벨 (1~8) */
        lv_obj_t * lbl_num = lv_label_create(col);
        lv_label_set_text_fmt(lbl_num, "%d", i + 1);
        lv_obj_set_style_text_color(lbl_num, lv_color_hex(0x2DE0C7), 0);
        lv_obj_set_style_text_font(lbl_num, &lv_font_montserrat_12, 0);

        /* 하단 조절 버튼 */
        char buf_val[4];
        snprintf(buf_val, sizeof(buf_val), "%d", g_seq_con.repeat_page[i]);
        
        ui->repeat_btns[i] = mode_make_btn(col, buf_val);
        lv_obj_set_size(ui->repeat_btns[i], 32, 25); // 작게 축소
        lv_obj_add_style(ui->repeat_btns[i], &g_st_set_btn, 0);
        lv_obj_add_style(ui->repeat_btns[i], &g_st_set_btn_focus, LV_STATE_FOCUSED);
        lv_obj_add_style(ui->repeat_btns[i], &g_st_set_btn_focus, LV_STATE_EDITED);
        
        lv_obj_set_user_data(ui->repeat_btns[i], (void*)(uintptr_t)i);
        lv_obj_add_event_cb(ui->repeat_btns[i], repeat_slot_btn_event_cb, LV_EVENT_ALL, ui);
    }

    /* ================= Close Button ================= */
    ui->INT_btn_close = lv_btn_create(ui->INT_panel);
    lv_obj_set_size(ui->INT_btn_close, LV_PCT(100), 34);
    lv_obj_set_style_bg_color(ui->INT_btn_close, lv_color_hex(0x1C2B34), 0);
    lv_obj_set_style_bg_opa(ui->INT_btn_close, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(ui->INT_btn_close, 6, 0);
    lv_obj_set_style_border_width(ui->INT_btn_close, 1, 0);
    lv_obj_set_style_border_color(ui->INT_btn_close, lv_color_hex(0x2DE0C7), 0);
    lv_obj_add_event_cb(ui->INT_btn_close, Int_close_btn_cb, LV_EVENT_CLICKED, ui);

    lv_obj_t * lbl = lv_label_create(ui->INT_btn_close);
    lv_label_set_text(lbl, "CLOSE");
    lv_obj_center(lbl);
    lv_obj_add_style(ui->INT_btn_close, &g_st_set_btn, 0);
    lv_obj_add_style(ui->INT_btn_close, &g_st_set_btn_focus, LV_STATE_FOCUSED);
    lv_obj_add_style(ui->INT_btn_close, &g_st_set_btn_focus, LV_STATE_PRESSED);

    /* ================= Group (Encoder/Keypad) ================= */
    ui->INT_grp_prev = s_group;
    ui->INT_grp = lv_group_create();
    lv_group_set_wrap(ui->INT_grp, true);
    lv_group_set_editing(ui->INT_grp, false);
    lv_group_set_default(ui->INT_grp);

    lv_indev_t * enc = lv_port_indev_get_encoder();
    lv_indev_t * kp  = lv_port_indev_get_keypad();
    if(enc) lv_indev_set_group(enc, ui->INT_grp);
    if(kp)  lv_indev_set_group(kp,  ui->INT_grp);

    if(enc) lv_indev_wait_release(enc);
    if(kp)  lv_indev_wait_release(kp);

    /* 그룹에 객체 순서대로 추가 */
    lv_group_add_obj(ui->INT_grp, btn_interlock); 
    lv_group_add_obj(ui->INT_grp, ui->int_btn_start);
    lv_group_add_obj(ui->INT_grp, ui->int_btn_end);
    
    // 새로 추가한 8개 REPEAT 버튼도 그룹에 등록
    for(int i = 0; i < 8; i++) {
        lv_group_add_obj(ui->INT_grp, ui->repeat_btns[i]);
    }
    
    lv_group_add_obj(ui->INT_grp, ui->INT_btn_close);

    lv_group_focus_obj(btn_interlock); // 시작 시 첫 번째 요소에 포커스
}

void int_single_btn_event_cb(lv_event_t * e)
{
    ui_strobe_t * ui = (ui_strobe_t *)lv_event_get_user_data(e);
    if(!ui) return;

    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * btn = lv_event_get_target(e);

    /* --- 1. 엔코더 클릭 시: Editing 모드 토글 --- */
    if(code == LV_EVENT_CLICKED) {
        if(ui->INT_grp) {
            bool ed = lv_group_get_editing(ui->INT_grp);
            lv_group_set_editing(ui->INT_grp, !ed); // 편집 모드 On/Off 전환

            lv_indev_t * enc = lv_port_indev_get_encoder();
            if(enc) lv_indev_wait_release(enc);
        }
        return;
    }

    /* --- 2. 편집 모드 중 엔코더 회전 시: 값 순환 --- */
    if(code == LV_EVENT_KEY) {
        uint32_t key = lv_event_get_key(e);

        if(key == LV_KEY_ENTER) {
            if(ui->INT_grp) {
                bool ed = lv_group_get_editing(ui->INT_grp);
                lv_group_set_editing(ui->INT_grp, !ed);
            }
            return;
        }

        int step = 0;
        if(key == LV_KEY_LEFT || key == LV_KEY_PREV) step = -1;
        else if(key == LV_KEY_RIGHT || key == LV_KEY_NEXT) step = +1;
        else return;

        /* 순환할 값 배열 */
        static const uint8_t vals[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        int current_idx = 0;

        /* 현재 값이 배열의 몇 번째 인덱스인지 찾기 */
        for(int i = 0; i < 8; i++) {
            if(ui->int_sel_idx == vals[i]) {
                current_idx = i;
                break;
            }
        }

        /* 인덱스 증감 및 랩어라운드(Wraparound) 적용 */
        current_idx = (current_idx + step + 8) % 8; 

        /* 새로운 값 저장 */
        ui->int_sel_idx = vals[current_idx];

        /* 버튼 텍스트 업데이트 */
        int_set_btn_text(btn, ui->int_sel_idx);

        /* 기존 로직 유지: g_interlock 업데이트 (인덱스 + 1) */
        uint8_t n_vlue = current_idx + 1;
        g_interlock = n_vlue;
        g_trig_con.interlock = g_interlock;

        /* INT 라벨 갱신 */
        if(ui->lbl_interlock) {
            char buf[16];
            snprintf(buf, sizeof(buf), "INT: %lu", (unsigned long)ui->int_sel_idx);
            lv_label_set_text(ui->lbl_interlock, buf);
        }
    }
}

void Int_close_btn_cb(lv_event_t * e)
{
    ui_strobe_t * ui = (ui_strobe_t *)lv_event_get_user_data(e);
    if(!ui) return;

    if(lv_event_get_code(e) == LV_EVENT_CLICKED) {
        Int_window_close(ui);
    }
}

/* ================= REPEAT 윈도우 닫기 콜백 ================= */

/* ================= REPEAT 값 순환 변경 콜백 (0->1->2->3->4->5->0) ================= */
static void repeat_slot_btn_event_cb(lv_event_t * e)
{
    ui_strobe_t * ui = (ui_strobe_t *)lv_event_get_user_data(e);
    if(!ui) return;

    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * btn = lv_event_get_target(e);
    
    /* 몇 번째 슬롯(0~7)인지 추출 */
    int slot_idx = (int)(uintptr_t)lv_obj_get_user_data(btn);

    /* 1. 클릭 시: 편집(Editing) 모드 토글 */
    if(code == LV_EVENT_CLICKED) {
        /* ★ 수정됨: repeat_grp가 아닌 INT_grp를 사용합니다! */
        if(ui->INT_grp) {
            bool ed = lv_group_get_editing(ui->INT_grp);
            lv_group_set_editing(ui->INT_grp, !ed);
            
            lv_indev_t * enc = lv_port_indev_get_encoder();
            if(enc) lv_indev_wait_release(enc);
        }
        return;
    }

    /* 2. 엔코더 회전(KEY) 이벤트 처리 */
    if(code == LV_EVENT_KEY) {
        uint32_t key = lv_event_get_key(e);

        if(key == LV_KEY_ENTER) {
            /* ★ 수정됨: repeat_grp가 아닌 INT_grp를 사용합니다! */
            if(ui->INT_grp) {
                bool ed = lv_group_get_editing(ui->INT_grp);
                lv_group_set_editing(ui->INT_grp, !ed);
            }
            return;
        }

        int step = 0;
        if(key == LV_KEY_LEFT || key == LV_KEY_PREV) step = -1;
        else if(key == LV_KEY_RIGHT || key == LV_KEY_NEXT) step = +1;
        else return;

        /* 현재 설정값 읽기 (0~5) */
        int val = g_seq_con.repeat_page[slot_idx];

        /* 순환(Wraparound) 적용 */
        val = (val + step + 6) % 6;

        /* 데이터 저장 */
        g_seq_con.repeat_page[slot_idx] = (uint8_t)val;
        eeprom_save_sys();

        /* 버튼 텍스트 업데이트 */
        char buf[8];
        snprintf(buf, sizeof(buf), "%d", val);
        lv_label_set_text(lv_obj_get_child(btn, 0), buf);
    }
}


void int_set_btn_text(lv_obj_t * btn, uint8_t v)
{
    if(!btn) return;

    lv_obj_t * lbl = lv_obj_get_child(btn, 0);
    if(!lbl) return;

    char buf[8];
    lv_snprintf(buf, sizeof(buf), "%u", (unsigned)v);
    lv_label_set_text(lbl, buf);
}

// UI 추후에 변경해야함.
//
//
//repeat 버튼 시 동작
//  1    ->  2   ->  3   ->  4   ->  5   ->  6   ->  7   ->  8   (page SLOT 번호)
// (0-5) |  (0-5) |  (0-5) |  (0-5) |  (0-5) |  (0-5) |  (0-5) | (repeat 0-5)
//


// 사용자가 먼저 [page]번호를 고르고, repeat 버튼을 눌러서 선택후에 

// g_seq_con.repeat_page[page SLOT] = (0-5)(repeat 0-5)
// eeprom_save_sys();
