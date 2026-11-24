#ifndef FRONTENDAPPLICATION_HPP
#define FRONTENDAPPLICATION_HPP

#include <gui_generated/common/FrontendApplicationBase.hpp>

class FrontendHeap;

using namespace touchgfx;

class FrontendApplication : public FrontendApplicationBase
{
public:
    FrontendApplication(Model& m, FrontendHeap& heap);
    virtual ~FrontendApplication() { }

    virtual void handleTickEvent()
    {
        model.tick();
        FrontendApplicationBase::handleTickEvent();
    }

    /** Schedules a NoTransition switch to atomospheric_pressure. */
    void gotoatomospheric_pressureScreenNoTransition();
    /** Schedules a NoTransition switch to battery_monitor. */
    void gotobattery_monitorScreenNoTransition();
    /** Schedules a NoTransition switch to buletooth. */
    void gotobuletoothScreenNoTransition();
    /** Schedules a NoTransition switch to heart_rate. */
    void gotoheart_rateScreenNoTransition();
    /** Schedules a NoTransition switch to password. */
    void gotopasswordScreenNoTransition();
    /** Schedules a NoTransition switch to setting_btn. */
    void gotosetting_btnScreenNoTransition();
    /** Schedules a NoTransition switch to sport_steps. */
    void gotosport_stepsScreenNoTransition();
    /** Schedules a NoTransition switch to temperature. */
    void gototemperatureScreenNoTransition();
    /** Schedules a NoTransition switch to timer_btn. */
    void gototimer_btnScreenNoTransition();
private:
    touchgfx::Callback<FrontendApplication> menuTransitionCallback;

    void scheduleMenuTransition(void (FrontendApplication::*impl)());
    void gotoatomospheric_pressureScreenNoTransitionImpl();
    void gotobattery_monitorScreenNoTransitionImpl();
    void gotobuletoothScreenNoTransitionImpl();
    void gotoheart_rateScreenNoTransitionImpl();
    void gotopasswordScreenNoTransitionImpl();
    void gotosetting_btnScreenNoTransitionImpl();
    void gotosport_stepsScreenNoTransitionImpl();
    void gototemperatureScreenNoTransitionImpl();
    void gototimer_btnScreenNoTransitionImpl();
};

#endif // FRONTENDAPPLICATION_HPP
