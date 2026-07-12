#include "MyScreen.h"
#include "displayapp/DisplayApp.h"

using namespace Pinetime::Applications::Screens;

MyScreen::MyScreen() {
  uint32_t counter = 0;
  passkeyLabel = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(passkeyLabel, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_YELLOW);
  lv_obj_set_style_local_text_font(passkeyLabel, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, &jetbrains_mono_42);
  lv_label_set_text_fmt(passkeyLabel, "%06u", counter);
  lv_obj_align(passkeyLabel, nullptr, LV_ALIGN_CENTER, 0, -20);
}

MyScreen::~MyScreen() {
  lv_obj_clean(lv_scr_act());
}
