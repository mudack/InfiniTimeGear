#include "MyScreen.h"

#include "displayapp/InfiniTimeTheme.h"
#include "components/worklog/WorklogController.h"

#include <cstdio>

using namespace Pinetime::Applications::Screens;

MyScreen::MyScreen(Pinetime::Controllers::WorklogController& worklogController) : worklogController {worklogController} {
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

  for (uint8_t column = 0; column < 5; column++) {
    lv_table_set_col_width(workTable, column, columnWidths[column]);
    lv_table_set_cell_value(workTable, 0, column, headings[column]);
    lv_table_set_cell_type(workTable, 0, column, LV_TABLE_PART_CELL2);
    lv_table_set_cell_align(workTable, 0, column, LV_LABEL_ALIGN_CENTER);
  }

  weekTotalLabel = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(weekTotalLabel, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, Colors::orange);
  lv_obj_align(weekTotalLabel, lv_scr_act(), LV_ALIGN_IN_BOTTOM_MID, 0, -12);

  RenderWeek();
}

MyScreen::~MyScreen() {
  lv_obj_clean(lv_scr_act());
}

bool MyScreen::OnTouchEvent(TouchEvents event) {
  if (event == TouchEvents::SwipeRight && weekIndex == 0) {
    Pinetime::Controllers::WorkWeekEntry previousWeek;
    if (worklogController.GetWeek(1, previousWeek)) {
      weekIndex = 1;
      RenderWeek();
    }
    return true;
  }

  if (event == TouchEvents::SwipeLeft && weekIndex == 1) {
    weekIndex = 0;
    RenderWeek();
    return true;
  }

  return false;
}

void MyScreen::RefreshFromWorklog() {
  weekIndex = 0;
  RenderWeek();
}

void MyScreen::RenderWeek() {
  Pinetime::Controllers::WorkWeekEntry week;
  if (!worklogController.GetWeek(weekIndex, week)) {
    lv_label_set_text_static(titleLabel, "NO WORKLOG DATA");
    lv_label_set_text_static(weekTotalLabel, "");
    return;
  }

  lv_label_set_text_fmt(titleLabel, "WORK WEEK %u", static_cast<unsigned>(week.isoWeek));

  uint16_t weekTotal = 0;
  for (uint8_t row = 0; row < week.days.size(); row++) {
    const auto& day = week.days[row];
    char date[6];
    char start[6];
    char finish[6];
    char breakDuration[6];
    char total[6];

    std::snprintf(date, sizeof(date), "%02u.%02u", static_cast<unsigned>((day.date / 100) % 100), static_cast<unsigned>(day.date % 100));
    if (day.hasWork) {
      std::snprintf(start,
                    sizeof(start),
                    "%02u:%02u",
                    static_cast<unsigned>(day.startMinutes / 60),
                    static_cast<unsigned>(day.startMinutes % 60));
      std::snprintf(finish,
                    sizeof(finish),
                    "%02u:%02u",
                    static_cast<unsigned>(day.finishMinutes / 60),
                    static_cast<unsigned>(day.finishMinutes % 60));
      std::snprintf(breakDuration,
                    sizeof(breakDuration),
                    "%u:%02u",
                    static_cast<unsigned>(day.breakMinutes / 60),
                    static_cast<unsigned>(day.breakMinutes % 60));
      const auto dayTotal = Pinetime::Controllers::WorklogController::TotalMinutes(day);
      std::snprintf(total, sizeof(total), "%u:%02u", static_cast<unsigned>(dayTotal / 60), static_cast<unsigned>(dayTotal % 60));
      weekTotal += dayTotal;
    } else {
      std::snprintf(start, sizeof(start), "-");
      std::snprintf(finish, sizeof(finish), "-");
      std::snprintf(breakDuration, sizeof(breakDuration), "-");
      std::snprintf(total, sizeof(total), "-");
    }

    const char* values[] = {date, start, finish, breakDuration, total};
    for (uint8_t column = 0; column < 5; column++) {
      lv_table_set_cell_value(workTable, row + 1, column, values[column]);
      lv_table_set_cell_align(workTable, row + 1, column, LV_LABEL_ALIGN_CENTER);
    }
  }

  lv_label_set_text_fmt(weekTotalLabel, "WEEK TOTAL %u:%02u", static_cast<unsigned>(weekTotal / 60), static_cast<unsigned>(weekTotal % 60));
}
