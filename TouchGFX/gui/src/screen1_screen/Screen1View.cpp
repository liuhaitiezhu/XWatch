#include <gui/screen1_screen/Screen1View.hpp>
#include <images/BitmapDatabase.hpp>

namespace
{
static const touchgfx::BitmapId menuBitmaps[] = {
    BITMAP_ATMOSPHERIC_PRESSURE_BTN_V2_ID,
    BITMAP_BATTERY_MONITOR_BTN_V2_ID,
    BITMAP_BLUETOOTH_SETTINGS_BTN_V2_ID,
    BITMAP_HEART_RATE_SPO2_BTN_V2_ID,
    BITMAP_PASSWORD_SETTINGS_BTN_V2_ID,
    BITMAP_SETTINGS_BTN_V2_ID,
    BITMAP_SPORT_STEPS_BTN_V2_ID,
    BITMAP_TEMPERATURE_HUMIDITY_BTN_V2_ID,
    BITMAP_TIMER_BTN_V2_ID,
};
} // namespace

Screen1View::Screen1View() :
    scrollList1ItemSelectedCallback(this, &Screen1View::scrollList1ItemSelectedHandler)
{

}

void Screen1View::setupScreen()
{
    Screen1ViewBase::setupScreen();
    scrollList1.setItemSelectedCallback(scrollList1ItemSelectedCallback);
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

void Screen1View::scrollList1ItemSelectedHandler(int16_t itemSelected)
{
    switch (itemSelected)
    {
    case 0:
        application().gotoatomospheric_pressureScreenNoTransition();
        break;
    case 1:
        application().gotobattery_monitorScreenNoTransition();
        break;
    case 2:
        application().gotobuletoothScreenNoTransition();
        break;
    case 3:
        application().gotoheart_rateScreenNoTransition();
        break;
    case 4:
        application().gotopasswordScreenNoTransition();
        break;
    case 5:
        application().gotosetting_btnScreenNoTransition();
        break;
    case 6:
        application().gotosport_stepsScreenNoTransition();
        break;
    case 7:
        application().gototemperatureScreenNoTransition();
        break;
    case 8:
        application().gototimer_btnScreenNoTransition();
        break;
    default:
        break;
    }
}
