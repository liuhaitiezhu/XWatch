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

    // Menu destinations use the same deferred transition without animation.
    void gotoatomospheric_pressureScreenNoTransition();
    void gotobattery_monitorScreenNoTransition();
    void gotobuletoothScreenNoTransition();
    void gotoheart_rateScreenNoTransition();
    void gotopasswordScreenNoTransition();
    void gotosetting_btnScreenNoTransition();
    void gotosport_stepsScreenNoTransition();
    void gototemperatureScreenNoTransition();
    void gototimer_btnScreenNoTransition();
private:
    template <class ViewType, class PresenterType>
    void scheduleMenuTransition();

    template <class ViewType, class PresenterType>
    void transitionToMenuPage();

    touchgfx::Callback<FrontendApplication> menuTransitionCallback;
};

#endif // FRONTENDAPPLICATION_HPP
