#include "MyScreen.h"

#include "displayapp/InfiniTimeTheme.h"

using namespace Pinetime::Applications::Screens;

MyScreen::MyScreen() {
  titleLabel = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(titleLabel, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_CYAN);
  lv_label_set_text_static(titleLabel, "WORK WEEK");
  lv_obj_align(titleLabel, lv_scr_act(), LV_ALIGN_IN_TOP_MID, 0, 4);

  workTable = lv_table_create(lv_scr_act(), nullptr);
  lv_obj_set_size(workTable, 224, 172);
  lv_obj_align(workTable, lv_scr_act(), LV_ALIGN_IN_TOP_MID, 0, 32);
  lv_table_set_col_cnt(workTable, 5);
  lv_table_set_row_cnt(workTable, 8);

  lv_obj_set_style_local_pad_left(workTable, LV_TABLE_PART_CELL1, LV_STATE_DEFAULT, 1);
  lv_obj_set_style_local_pad_right(workTable, LV_TABLE_PART_CELL1, LV_STATE_DEFAULT, 1);
  lv_obj_set_style_local_pad_top(workTable, LV_TABLE_PART_CELL1, LV_STATE_DEFAULT, 3);
  lv_obj_set_style_local_pad_bottom(workTable, LV_TABLE_PART_CELL1, LV_STATE_DEFAULT, 3);
  lv_obj_set_style_local_text_font(workTable, LV_TABLE_PART_CELL1, LV_STATE_DEFAULT, &lv_font_montserrat_14);
  lv_obj_set_style_local_text_color(workTable, LV_TABLE_PART_CELL1, LV_STATE_DEFAULT, Colors::lightGray);

  lv_obj_set_style_local_bg_color(workTable, LV_TABLE_PART_CELL2, LV_STATE_DEFAULT, Colors::bgAlt);
  lv_obj_set_style_local_pad_left(workTable, LV_TABLE_PART_CELL2, LV_STATE_DEFAULT, 1);
  lv_obj_set_style_local_pad_right(workTable, LV_TABLE_PART_CELL2, LV_STATE_DEFAULT, 1);
  lv_obj_set_style_local_pad_top(workTable, LV_TABLE_PART_CELL2, LV_STATE_DEFAULT, 3);
  lv_obj_set_style_local_pad_bottom(workTable, LV_TABLE_PART_CELL2, LV_STATE_DEFAULT, 3);
  lv_obj_set_style_local_text_color(workTable, LV_TABLE_PART_CELL2, LV_STATE_DEFAULT, LV_COLOR_CYAN);
  lv_obj_set_style_local_text_font(workTable, LV_TABLE_PART_CELL2, LV_STATE_DEFAULT, &lv_font_montserrat_14);

  constexpr uint8_t columnWidths[] = {42, 43, 43, 42, 54};
  constexpr const char* headings[] = {"Date", "In", "Out", "Brk", "Total"};
  constexpr const char* rows[][5] = {
    {"03.08", "10:00", "18:10", "0:45", "7:25"},
    {"04.08", "08:00", "18:20", "1:00", "9:20"},
    {"05.08", "08:00", "18:18", "1:00", "9:18"},
    {"06.08", "08:05", "17:20", "1:00", "8:15"},
    {"07.08", "08:00", "16:00", "0:30", "7:30"},
    {"08.08", "-", "-", "-", "-"},
    {"09.08", "-", "-", "-", "-"},
  };

  for (uint8_t column = 0; column < 5; column++) {
    lv_table_set_col_width(workTable, column, columnWidths[column]);
    lv_table_set_cell_value(workTable, 0, column, headings[column]);
    lv_table_set_cell_type(workTable, 0, column, LV_TABLE_PART_CELL2);
    lv_table_set_cell_align(workTable, 0, column, LV_LABEL_ALIGN_CENTER);
  }

  for (uint8_t row = 0; row < 7; row++) {
    for (uint8_t column = 0; column < 5; column++) {
      lv_table_set_cell_value(workTable, row + 1, column, rows[row][column]);
      lv_table_set_cell_align(workTable, row + 1, column, LV_LABEL_ALIGN_CENTER);
    }
  }

  weekTotalLabel = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(weekTotalLabel, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, Colors::orange);
  lv_label_set_text_static(weekTotalLabel, "WEEK TOTAL 41:48");
  lv_obj_align(weekTotalLabel, lv_scr_act(), LV_ALIGN_IN_BOTTOM_MID, 0, -12);
}

MyScreen::~MyScreen() {
  lv_obj_clean(lv_scr_act());
}
