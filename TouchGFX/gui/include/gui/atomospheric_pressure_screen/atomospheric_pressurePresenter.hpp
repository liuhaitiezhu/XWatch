#ifndef ATOMOSPHERIC_PRESSUREPRESENTER_HPP
#define ATOMOSPHERIC_PRESSUREPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class atomospheric_pressureView;

class atomospheric_pressurePresenter : public touchgfx::Presenter, public ModelListener
{
public:
    atomospheric_pressurePresenter(atomospheric_pressureView& v);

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

    virtual ~atomospheric_pressurePresenter() {}

private:
    atomospheric_pressurePresenter();

    atomospheric_pressureView& view;
};

#endif // ATOMOSPHERIC_PRESSUREPRESENTER_HPP
