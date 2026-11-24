#ifndef HEART_RATEPRESENTER_HPP
#define HEART_RATEPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class heart_rateView;

class heart_ratePresenter : public touchgfx::Presenter, public ModelListener
{
public:
    heart_ratePresenter(heart_rateView& v);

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

    virtual ~heart_ratePresenter() {}

private:
    heart_ratePresenter();

    heart_rateView& view;
};

#endif // HEART_RATEPRESENTER_HPP
