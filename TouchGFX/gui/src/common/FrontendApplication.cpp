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

template <class ViewType, class PresenterType>
void FrontendApplication::transitionToMenuPage()
{
    touchgfx::makeTransition<ViewType, PresenterType, touchgfx::NoTransition, Model>(
        &currentScreen, &currentPresenter, frontendHeap, &currentTransition, &model);
}

template <class ViewType, class PresenterType>
void FrontendApplication::scheduleMenuTransition()
{
    menuTransitionCallback = touchgfx::Callback<FrontendApplication>(
        this, &FrontendApplication::transitionToMenuPage<ViewType, PresenterType>);
    pendingScreenTransitionCallback = &menuTransitionCallback;
}

void FrontendApplication::gotoatomospheric_pressureScreenNoTransition()
{
    scheduleMenuTransition<atomospheric_pressureView, atomospheric_pressurePresenter>();
}

void FrontendApplication::gotobattery_monitorScreenNoTransition()
{
    scheduleMenuTransition<battery_monitorView, battery_monitorPresenter>();
}

void FrontendApplication::gotobuletoothScreenNoTransition()
{
    scheduleMenuTransition<buletoothView, buletoothPresenter>();
}

void FrontendApplication::gotoheart_rateScreenNoTransition()
{
    scheduleMenuTransition<heart_rateView, heart_ratePresenter>();
}

void FrontendApplication::gotopasswordScreenNoTransition()
{
    scheduleMenuTransition<passwordView, passwordPresenter>();
}

void FrontendApplication::gotosetting_btnScreenNoTransition()
{
    scheduleMenuTransition<setting_btnView, setting_btnPresenter>();
}

void FrontendApplication::gotosport_stepsScreenNoTransition()
{
    scheduleMenuTransition<sport_stepsView, sport_stepsPresenter>();
}

void FrontendApplication::gototemperatureScreenNoTransition()
{
    scheduleMenuTransition<temperatureView, temperaturePresenter>();
}

void FrontendApplication::gototimer_btnScreenNoTransition()
{
    scheduleMenuTransition<timer_btnView, timer_btnPresenter>();
}
