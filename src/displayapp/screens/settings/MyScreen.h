#pragma once

#include "../Screen.h"
#include <lvgl/lvgl.h>

namespace Pinetime {
  namespace Controllers {
    class WorklogController;
    struct WorkWeekEntry;
  }

  namespace Applications {
    namespace Screens {

      class MyScreen : public Screen {
      public:
        explicit MyScreen(Pinetime::Controllers::WorklogController& worklogController);
        ~MyScreen() override;
        bool OnTouchEvent(TouchEvents event) override;
        void RefreshFromWorklog();

      private:
        void RenderWeek();

        Pinetime::Controllers::WorklogController& worklogController;
        uint8_t weekIndex = 0;
        lv_obj_t* titleLabel;
        lv_obj_t* workTable;
        lv_obj_t* weekTotalLabel;
      };
    }
  }
}
