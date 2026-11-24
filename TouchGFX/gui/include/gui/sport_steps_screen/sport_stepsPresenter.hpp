#ifndef SPORT_STEPSPRESENTER_HPP
#define SPORT_STEPSPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class sport_stepsView;

class sport_stepsPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    sport_stepsPresenter(sport_stepsView& v);

    /**
     * The activate function is called automatically when this screen is "switched in"
     * (ie. made active). Initialization logic can be placed here.
     */
    virtual void activate();

    /**
     * The deactivate function is called automatically when this screen is "switched out"
     * (ie. made inactive). Teardown functionality can be placed here.
     */
    virtual void deactivate();

    virtual ~sport_stepsPresenter() {}

private:
    sport_stepsPresenter();

    sport_stepsView& view;
};

#endif // SPORT_STEPSPRESENTER_HPP
