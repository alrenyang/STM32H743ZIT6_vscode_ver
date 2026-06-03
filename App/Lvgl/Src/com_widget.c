#include "com_widget.h"

const char * const mode_str_tbl[] = {
    "MODE: TRIGGER",
    "MODE: SEQUENCE",
    "MODE: RS232",
    "MODE: ETHERNET"
};




/*기본 버튼 스타일 공통 적용*/
lv_obj_t * mode_make_btn(lv_obj_t * parent, const char * txt)
{
    lv_obj_t * btn = lv_btn_create(parent);

    lv_obj_set_width(btn, LV_PCT(100));
    lv_obj_set_height(btn, 28);

    lv_obj_set_style_bg_color(btn, lv_color_hex(0x1C2B34), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(btn, 6, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(0x2DE0C7), 0);

    lv_obj_set_style_pad_all(btn, 4, 0);

    lv_obj_set_style_outline_width(btn, 2, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_color(btn, lv_color_hex(0x2DE0C7), LV_STATE_FOCUSED);
    lv_obj_set_style_outline_pad(btn, 2, LV_STATE_FOCUSED);

    lv_obj_set_style_bg_color(btn, lv_color_hex(0x243844), LV_STATE_FOCUSED);

    lv_obj_t * lbl = lv_label_create(btn);
    lv_label_set_text(lbl, txt);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(lbl, lv_color_hex(0xCFEFF0), 0);
    lv_obj_center(lbl);

    return btn;
}

// void ch_panel_refresh(ui_strobe_t * ui)
// {
//     if(!ui) return;
//     uint16_t r = ui->sel_row;
//     if(r >= ui->ch_count) r = 0;

//     // st_trig_con * conf = get_trigger_con();
//     // st_channel_con * ch = &conf->ch_con[r];

//     st_channel_con * ch = NULL;

//     if(g_oper_mode >= 4)
//     {
//         g_oper_mode = 0;
//     }

//     if(g_oper_mode == 0){   //트리거 모드 일떄
//         st_trig_con * conf = get_trigger_con();
//         ch = &conf->ch_con[r];
//     }else if(g_oper_mode == 1){   //시퀀스 모드 일떄
//         st_seq_con * conf = get_sequence_con();
//         ch = &conf->page_con[ui->seq_page].ch_con[r];
//     }else {
//         return; // RS232/Ethernet면 여기선 처리 안 함
//     }

//     if(ui->ch_title) {
//         char t[24];
//         if(g_oper_mode == 0) {
//             lv_snprintf(t, sizeof(t), "CH %02u", (unsigned)(r+1));
//         }
//         else {
//             lv_snprintf(t, sizeof(t), "P%u CH %02u", (unsigned)(ui->seq_page+1), (unsigned)(r+1));
//         }
//         lv_label_set_text(ui->ch_title, t);
//     }

//     if(ui->ch_item_val[0]) { char s[24]; lv_snprintf(s,sizeof(s),"%u", (unsigned)ch->on);    lv_label_set_text(ui->ch_item_val[0], s); }
//     if(ui->ch_item_val[1]) { char s[24]; lv_snprintf(s,sizeof(s),"%u", (unsigned)ch->delay); lv_label_set_text(ui->ch_item_val[1], s); }
//     if(ui->ch_item_val[2]) { char s[24]; lv_snprintf(s,sizeof(s),"%u", (unsigned)ch->block); lv_label_set_text(ui->ch_item_val[2], s); }
//     if(ui->ch_item_val[3]) { char s[8];  lv_snprintf(s,sizeof(s),"%c", trig_mode_to_char(ch->trig_mode)); lv_label_set_text(ui->ch_item_val[3], s); }
// }