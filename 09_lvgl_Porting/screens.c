#include <string.h>

#include "screens.h"
#include "images.h"
#include "fonts.h"
#include "actions.h"
#include "vars.h"
#include "styles.h"
#include "ui.h"

#include <string.h>

objects_t objects;
lv_obj_t *tick_value_change_obj;

void create_screen_main() {
    lv_obj_t *obj = lv_obj_create(0);
    objects.main = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 800, 480);
    {
        lv_obj_t *parent_obj = obj;
        {
            lv_obj_t *obj = lv_img_create(parent_obj);
            lv_obj_set_pos(obj, 160, 182);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_tazzari);
        }
        {
            lv_obj_t *obj = lv_label_create(parent_obj);
            lv_obj_set_pos(obj, 441, 60);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "km/h");
        }
        {
            // lblOdo
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_odo = obj;
            lv_obj_set_pos(obj, -64, 218);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "999999");
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_RIGHT_MID, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            lv_obj_t *obj = lv_label_create(parent_obj);
            lv_obj_set_pos(obj, 742, 453);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "ODO");
        }
        {
            // imgHighbeam
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_highbeam = obj;
            lv_obj_set_pos(obj, 26, 204);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_vollicht);
        }
        {
            // imgLowbeam
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_lowbeam = obj;
            lv_obj_set_pos(obj, 64, 204);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_abblendlicht);
        }
        {
            // imgDrl
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_drl = obj;
            lv_obj_set_pos(obj, 107, 204);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_drl);
        }
        {
            // imgRearlight
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_rearlight = obj;
            lv_obj_set_pos(obj, 611, 206);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_ruecklicht);
        }
        {
            // imgReverselight
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_reverselight = obj;
            lv_obj_set_pos(obj, 611, 208);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_rueckfahrlicht);
        }
        {
            // imgFogrear
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_fogrear = obj;
            lv_obj_set_pos(obj, 628, 206);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_nebellicht);
        }
        {
            // btnRst
            lv_obj_t *obj = lv_btn_create(parent_obj);
            objects.btn_rst = obj;
            lv_obj_set_pos(obj, 23, 419);
            lv_obj_set_size(obj, 100, 50);
            lv_obj_add_event_cb(obj, action_set_global_eez_event, LV_EVENT_PRESSED, (void *)0);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xff17151a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xff17151a), LV_PART_MAIN | LV_STATE_PRESSED);
        }
        {
            lv_obj_t *obj = lv_label_create(parent_obj);
            lv_obj_set_pos(obj, 25, 453);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "TRIP");
        }
        {
            // lblTrip
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_trip = obj;
            lv_obj_set_pos(obj, 64, 448);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "9999");
            lv_obj_add_event_cb(obj, action_set_global_eez_event, LV_EVENT_PRESSED, (void *)0);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            lv_obj_t *obj = lv_obj_create(parent_obj);
            lv_obj_set_pos(obj, 9, 59);
            lv_obj_set_size(obj, 50, 50);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // imgIconIndLeft
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_icon_ind_left = obj;
            lv_obj_set_pos(obj, 250, 20);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_icon_blinker);
        }
        {
            // imgIconIndRight
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_icon_ind_right = obj;
            lv_obj_set_pos(obj, 500, 20);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_icon_blinker);
            lv_img_set_angle(obj, 1800);
        }
        {
            // imgIconLowbeam
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_icon_lowbeam = obj;
            lv_obj_set_pos(obj, 25, 84);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_icon_abblendlicht_cor);
        }
        {
            // imgIconHighbeam
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_icon_highbeam = obj;
            lv_obj_set_pos(obj, 25, 20);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_icon_vollicht);
        }
        {
            // imgIconLight
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_icon_light = obj;
            lv_obj_set_pos(obj, 90, 89);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_icon_abblendlicht);
        }
        {
            // imgIconFogRear
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_icon_fog_rear = obj;
            lv_obj_set_pos(obj, 725, 19);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_icon_nebellicht_hinten);
        }
        {
            // imgIconPark
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_icon_park = obj;
            lv_obj_set_pos(obj, 725, 68);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_icon_handbremse);
        }
        {
            // imgIconDrl
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_icon_drl = obj;
            lv_obj_set_pos(obj, 90, 20);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_icon_drl);
        }
        {
            // lblGear
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_gear = obj;
            lv_obj_set_pos(obj, 380, 88);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "D");
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_48, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // chtPwusage
            lv_obj_t *obj = lv_chart_create(parent_obj);
            objects.cht_pwusage = obj;
            lv_obj_set_pos(obj, 25, 156);
            lv_obj_set_size(obj, 180, 100);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xff15171a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_color(obj, lv_color_hex(0xff15171a), LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // barSoc
            lv_obj_t *obj = lv_bar_create(parent_obj);
            objects.bar_soc = obj;
            lv_obj_set_pos(obj, 300, 417);
            lv_obj_set_size(obj, 200, 20);
            lv_bar_set_value(obj, 25, LV_ANIM_OFF);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xff00ff3d), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xff44925e), LV_PART_INDICATOR | LV_STATE_DEFAULT);
        }
        {
            // lblSoc
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_soc = obj;
            lv_obj_set_pos(obj, 382, 448);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "20%");
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // lblVolt
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_volt = obj;
            lv_obj_set_pos(obj, 464, 448);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "48V");
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // lblCurr
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_curr = obj;
            lv_obj_set_pos(obj, 300, 448);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "150A");
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // lblSpeed
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_speed = obj;
            lv_obj_set_pos(obj, 0, -182);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "102");
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_48, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // imgIconBreak
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_icon_break = obj;
            lv_obj_set_pos(obj, 660, 68);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_icon_creak);
        }
        {
            // lblVoltMinMax
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_volt_min_max = obj;
            lv_obj_set_pos(obj, 550, 451);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "2.31V/3.02V");
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // lblTempMinMax
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_temp_min_max = obj;
            lv_obj_set_pos(obj, 182, 450);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "2.31V/3.02V");
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_16, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // ImgIconBat
            lv_obj_t *obj = lv_img_create(parent_obj);
            objects.img_icon_bat = obj;
            lv_obj_set_pos(obj, 661, 12);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_img_set_src(obj, &img_bat);
        }
    }
}

void tick_screen_main() {
}


void create_screens() {
    lv_disp_t *dispp = lv_disp_get_default();
    lv_theme_t *theme = lv_theme_default_init(dispp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED), true, LV_FONT_DEFAULT);
    lv_disp_set_theme(dispp, theme);
    
    create_screen_main();
}

typedef void (*tick_screen_func_t)();

tick_screen_func_t tick_screen_funcs[] = {
    tick_screen_main,
};

void tick_screen(int screen_index) {
    tick_screen_funcs[screen_index]();
}
