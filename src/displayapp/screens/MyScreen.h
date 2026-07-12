#pragma once

#include "Screen.h"
#include <lvgl/lvgl.h>

namespace Pinetime {
  namespace Applications {
    namespace Screens {

      class MyScreen : public Screen {
      public:
        explicit MyScreen(uint32_t key);
        ~MyScreen() override;

      private:
        lv_obj_t* passkeyLabel;
      };
    }
  }
}
