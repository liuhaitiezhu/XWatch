#ifndef SPORT_STEPSVIEW_HPP
#define SPORT_STEPSVIEW_HPP

#include <gui_generated/sport_steps_screen/sport_stepsViewBase.hpp>
#include <gui/sport_steps_screen/sport_stepsPresenter.hpp>

class sport_stepsView : public sport_stepsViewBase
{
public:
    sport_stepsView();
    virtual ~sport_stepsView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
protected:
};

#endif // SPORT_STEPSVIEW_HPP
