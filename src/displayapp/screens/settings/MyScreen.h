#pragma once

#include "../Screen.h"
#include <lvgl/lvgl.h>

namespace Pinetime {
  namespace Applications {
    namespace Screens {

      class MyScreen : public Screen {
      public:
        explicit MyScreen();
        ~MyScreen() override;

      private:
        lv_obj_t* titleLabel;
        lv_obj_t* workTable;
        lv_obj_t* weekTotalLabel;
      };
    }
  }
}
