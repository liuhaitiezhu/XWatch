#include <gui/common/FrontendApplication.hpp>
#include <gui/screen1_screen/Screen1View.hpp>
#include <images/BitmapDatabase.hpp>

namespace
{
struct MenuEntry
{
    touchgfx::BitmapId bitmap;
    void (FrontendApplication::*open)();
};

constexpr MenuEntry menuEntries[] = {
    {BITMAP_ATMOSPHERIC_PRESSURE_BTN_V2_ID, &FrontendApplication::gotoatomospheric_pressureScreenNoTransition},
    {BITMAP_BATTERY_MONITOR_BTN_V2_ID, &FrontendApplication::gotobattery_monitorScreenNoTransition},
    {BITMAP_BLUETOOTH_SETTINGS_BTN_V2_ID, &FrontendApplication::gotobuletoothScreenNoTransition},
    {BITMAP_HEART_RATE_SPO2_BTN_V2_ID, &FrontendApplication::gotoheart_rateScreenNoTransition},
    {BITMAP_PASSWORD_SETTINGS_BTN_V2_ID, &FrontendApplication::gotopasswordScreenNoTransition},
    {BITMAP_SETTINGS_BTN_V2_ID, &FrontendApplication::gotosetting_btnScreenNoTransition},
    {BITMAP_SPORT_STEPS_BTN_V2_ID, &FrontendApplication::gotosport_stepsScreenNoTransition},
    {BITMAP_TEMPERATURE_HUMIDITY_BTN_V2_ID, &FrontendApplication::gototemperatureScreenNoTransition},
    {BITMAP_TIMER_BTN_V2_ID, &FrontendApplication::gototimer_btnScreenNoTransition},
};

const MenuEntry* menuEntryAt(int16_t index)
{
    constexpr int16_t count = sizeof(menuEntries) / sizeof(menuEntries[0]);
    return index >= 0 && index < count ? &menuEntries[index] : nullptr;
}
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

void Screen1View::handleClickEvent(const touchgfx::ClickEvent& event)
{
    const auto type = event.getType();
    if (type == touchgfx::ClickEvent::RELEASED && pressedMenuItem != menuItemAt(event.getX(), event.getY()))
    {
        pressedMenuItem = -1;
    }

    Screen1ViewBase::handleClickEvent(event);
    // The list may snap to a row when it handles PRESSED.
    pressedMenuItem = type == touchgfx::ClickEvent::PRESSED ? menuItemAt(event.getX(), event.getY()) : -1;
}

int16_t Screen1View::menuItemAt(int16_t x, int16_t y)
{
    if (!scrollList1.isVisible() || !scrollList1.getAbsoluteRect().intersect(x, y))
    {
        return -1;
    }

    for (int16_t slot = 0; slot < scrollList1ListItems.getNumberOfDrawables(); ++slot)
    {
        const MenuItem& item = scrollList1ListItems[slot];
        if (item.isVisible() && item.getAbsoluteRect().intersect(x, y))
        {
            return scrollList1.getItem(slot);
        }
    }
    return -1;
}

void Screen1View::scrollList1UpdateItem(MenuItem& item, int16_t itemIndex)
{
    if (const MenuEntry* entry = menuEntryAt(itemIndex))
    {
        item.setBitmap(entry->bitmap);
    }
}

void Screen1View::scrollList1ItemSelectedHandler(int16_t itemSelected)
{
    if (pressedMenuItem != itemSelected)
    {
        return;
    }

    if (const auto* entry = menuEntryAt(itemSelected))
    {
        (application().*entry->open)();
    }
}
