#include <new>
#include <gui/common/FrontendApplication.hpp>
#include <gui/common/FrontendHeap.hpp>
#include <touchgfx/transitions/NoTransition.hpp>
#include <gui/atomospheric_pressure_screen/atomospheric_pressureView.hpp>
#include <gui/atomospheric_pressure_screen/atomospheric_pressurePresenter.hpp>
#include <gui/battery_monitor_screen/battery_monitorView.hpp>
#include <gui/battery_monitor_screen/battery_monitorPresenter.hpp>
#include <gui/buletooth_screen/buletoothView.hpp>
#include <gui/buletooth_screen/buletoothPresenter.hpp>
#include <gui/heart_rate_screen/heart_rateView.hpp>
#include <gui/heart_rate_screen/heart_ratePresenter.hpp>
#include <gui/password_screen/passwordView.hpp>
#include <gui/password_screen/passwordPresenter.hpp>
#include <gui/setting_btn_screen/setting_btnView.hpp>
#include <gui/setting_btn_screen/setting_btnPresenter.hpp>
#include <gui/sport_steps_screen/sport_stepsView.hpp>
#include <gui/sport_steps_screen/sport_stepsPresenter.hpp>
#include <gui/temperature_screen/temperatureView.hpp>
#include <gui/temperature_screen/temperaturePresenter.hpp>
#include <gui/timer_btn_screen/timer_btnView.hpp>
#include <gui/timer_btn_screen/timer_btnPresenter.hpp>

FrontendApplication::FrontendApplication(Model& m, FrontendHeap& heap)
    : FrontendApplicationBase(m, heap),
      menuTransitionCallback()
{

}

void FrontendApplication::scheduleMenuTransition(void (FrontendApplication::*impl)())
{
    menuTransitionCallback = touchgfx::Callback<FrontendApplication>(this, impl);
    pendingScreenTransitionCallback = &menuTransitionCallback;
}

void FrontendApplication::gotoatomospheric_pressureScreenNoTransition()
{
    scheduleMenuTransition(&FrontendApplication::gotoatomospheric_pressureScreenNoTransitionImpl);
}

void FrontendApplication::gotoatomospheric_pressureScreenNoTransitionImpl()
{
    touchgfx::makeTransition<atomospheric_pressureView, atomospheric_pressurePresenter, touchgfx::NoTransition, Model>(&currentScreen, &currentPresenter, frontendHeap, &currentTransition, &model);
}

void FrontendApplication::gotobattery_monitorScreenNoTransition()
{
    scheduleMenuTransition(&FrontendApplication::gotobattery_monitorScreenNoTransitionImpl);
}

void FrontendApplication::gotobattery_monitorScreenNoTransitionImpl()
{
    touchgfx::makeTransition<battery_monitorView, battery_monitorPresenter, touchgfx::NoTransition, Model>(&currentScreen, &currentPresenter, frontendHeap, &currentTransition, &model);
}

void FrontendApplication::gotobuletoothScreenNoTransition()
{
    scheduleMenuTransition(&FrontendApplication::gotobuletoothScreenNoTransitionImpl);
}

void FrontendApplication::gotobuletoothScreenNoTransitionImpl()
{
    touchgfx::makeTransition<buletoothView, buletoothPresenter, touchgfx::NoTransition, Model>(&currentScreen, &currentPresenter, frontendHeap, &currentTransition, &model);
}

void FrontendApplication::gotoheart_rateScreenNoTransition()
{
    scheduleMenuTransition(&FrontendApplication::gotoheart_rateScreenNoTransitionImpl);
}

void FrontendApplication::gotoheart_rateScreenNoTransitionImpl()
{
    touchgfx::makeTransition<heart_rateView, heart_ratePresenter, touchgfx::NoTransition, Model>(&currentScreen, &currentPresenter, frontendHeap, &currentTransition, &model);
}

void FrontendApplication::gotopasswordScreenNoTransition()
{
    scheduleMenuTransition(&FrontendApplication::gotopasswordScreenNoTransitionImpl);
}

void FrontendApplication::gotopasswordScreenNoTransitionImpl()
{
    touchgfx::makeTransition<passwordView, passwordPresenter, touchgfx::NoTransition, Model>(&currentScreen, &currentPresenter, frontendHeap, &currentTransition, &model);
}

void FrontendApplication::gotosetting_btnScreenNoTransition()
{
    scheduleMenuTransition(&FrontendApplication::gotosetting_btnScreenNoTransitionImpl);
}

void FrontendApplication::gotosetting_btnScreenNoTransitionImpl()
{
    touchgfx::makeTransition<setting_btnView, setting_btnPresenter, touchgfx::NoTransition, Model>(&currentScreen, &currentPresenter, frontendHeap, &currentTransition, &model);
}

void FrontendApplication::gotosport_stepsScreenNoTransition()
{
    scheduleMenuTransition(&FrontendApplication::gotosport_stepsScreenNoTransitionImpl);
}

void FrontendApplication::gotosport_stepsScreenNoTransitionImpl()
{
    touchgfx::makeTransition<sport_stepsView, sport_stepsPresenter, touchgfx::NoTransition, Model>(&currentScreen, &currentPresenter, frontendHeap, &currentTransition, &model);
}

void FrontendApplication::gototemperatureScreenNoTransition()
{
    scheduleMenuTransition(&FrontendApplication::gototemperatureScreenNoTransitionImpl);
}

void FrontendApplication::gototemperatureScreenNoTransitionImpl()
{
    touchgfx::makeTransition<temperatureView, temperaturePresenter, touchgfx::NoTransition, Model>(&currentScreen, &currentPresenter, frontendHeap, &currentTransition, &model);
}

void FrontendApplication::gototimer_btnScreenNoTransition()
{
    scheduleMenuTransition(&FrontendApplication::gototimer_btnScreenNoTransitionImpl);
}

void FrontendApplication::gototimer_btnScreenNoTransitionImpl()
{
    touchgfx::makeTransition<timer_btnView, timer_btnPresenter, touchgfx::NoTransition, Model>(&currentScreen, &currentPresenter, frontendHeap, &currentTransition, &model);
}
