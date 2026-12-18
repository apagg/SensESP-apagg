#include "features.h"

#ifdef FEATURE_OLED

#include <U8g2lib.h>
#include <Wire.h>

#include "config.h"

namespace apagg {

static U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

void setup_display() {
  u8g2.begin();
  u8g2.setFlipMode(1);
  display_text("SensESP", HOSTNAME);
}

void display_text(const char* title, const char* value) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB12_tr);
  u8g2.drawStr(0, 18, title);
  u8g2.drawStr(0, 50, value);
  u8g2.sendBuffer();
}

}  // namespace apagg

#else

namespace apagg {
void setup_display() {}
}  // namespace apagg

#endif
