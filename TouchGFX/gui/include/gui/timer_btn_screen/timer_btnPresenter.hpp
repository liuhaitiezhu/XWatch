#ifndef TIMER_BTNPRESENTER_HPP
#define TIMER_BTNPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class timer_btnView;

class timer_btnPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    timer_btnPresenter(timer_btnView& v);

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

    virtual ~timer_btnPresenter() {}

private:
    timer_btnPresenter();

    timer_btnView& view;
};

#endif // TIMER_BTNPRESENTER_HPP
