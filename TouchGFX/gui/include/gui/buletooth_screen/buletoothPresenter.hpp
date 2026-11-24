#ifndef BULETOOTHPRESENTER_HPP
#define BULETOOTHPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class buletoothView;

class buletoothPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    buletoothPresenter(buletoothView& v);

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

    virtual ~buletoothPresenter() {}

private:
    buletoothPresenter();

    buletoothView& view;
};

#endif // BULETOOTHPRESENTER_HPP
