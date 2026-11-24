#ifndef BATTERY_MONITORPRESENTER_HPP
#define BATTERY_MONITORPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class battery_monitorView;

class battery_monitorPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    battery_monitorPresenter(battery_monitorView& v);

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

    virtual ~battery_monitorPresenter() {}

private:
    battery_monitorPresenter();

    battery_monitorView& view;
};

#endif // BATTERY_MONITORPRESENTER_HPP
