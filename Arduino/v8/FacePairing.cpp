#include <Arduino.h>
#include <TFT_eSPI.h>

#include "Color.h"
#include "Display.h"
#include "Globals.h"
#include "Fonts.h"

namespace FacePairing {

  void render() {
    sprite.fillSprite(TFT_BLACK);

    sprite.setTextDatum(MC_DATUM);
    sprite.setTextColor(TFT_WHITE);

    sprite.loadFont(INTER_H3_FONT);
    sprite.drawString("Hi there!", 120, 64);
    sprite.drawString("Open the Canary app", 120, 120);
    sprite.drawString("and enter this code:", 120, 152);

    sprite.loadFont(INTER_H1_FONT);
    sprite.drawString(String(PASSKEY), 120, 220);

    sprite.pushSprite(0, 0);
  }

  void reRender() {
  }
}
