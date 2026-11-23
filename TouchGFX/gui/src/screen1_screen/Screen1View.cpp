#include <gui/screen1_screen/Screen1View.hpp>
#include <images/BitmapDatabase.hpp>

namespace
{
static const touchgfx::BitmapId menuBitmaps[] = {
    BITMAP_ATMOSPHERIC_PRESSURE_BTN_ID,
    BITMAP_BATTERY_MONITOR_BTN_ID,
    BITMAP_BLUETOOTH_SETTINGS_BTN_ID,
    BITMAP_HEART_RATE_SPO2_BTN_ID,
    BITMAP_PASSWORD_SETTINGS_BTN_ID,
    BITMAP_SETTINGS_BTN_ID,
    BITMAP_SPORT_STEPS_BTN_ID,
    BITMAP_TEMPERATURE_HUMIDITY_BTN_ID,
    BITMAP_TIMER_BTN_ID,
};
} // namespace

Screen1View::Screen1View()
{

}

void Screen1View::setupScreen()
{
    Screen1ViewBase::setupScreen();
}

void Screen1View::tearDownScreen()
{
    Screen1ViewBase::tearDownScreen();
}

void Screen1View::scrollList1UpdateItem(MenuItem& item, int16_t itemIndex)
{
    const int16_t count = static_cast<int16_t>(sizeof(menuBitmaps) / sizeof(menuBitmaps[0]));
    if (itemIndex >= 0 && itemIndex < count)
    {
        item.setBitmap(menuBitmaps[itemIndex]);
    }
}
