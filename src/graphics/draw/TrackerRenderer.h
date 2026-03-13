#pragma once

#if HAS_SCREEN

#include <OLEDDisplay.h>
#include <OLEDDisplayUi.h>

namespace graphics
{

class TrackerRenderer
{
  public:
    static bool isTrackerUiEnabled();

    static void drawTrackerHome(OLEDDisplay *display, OLEDDisplayUiState *state, int16_t x, int16_t y);
    static void drawTrackerTarget(OLEDDisplay *display, OLEDDisplayUiState *state, int16_t x, int16_t y);
    static void drawTrackerGps(OLEDDisplay *display, OLEDDisplayUiState *state, int16_t x, int16_t y);
    static void drawTrackerInfo(OLEDDisplay *display, OLEDDisplayUiState *state, int16_t x, int16_t y);

    static void handleSelectAction();
};

} // namespace graphics

#endif
