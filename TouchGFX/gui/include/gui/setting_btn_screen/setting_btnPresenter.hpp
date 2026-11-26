#ifndef SETTING_BTNPRESENTER_HPP
#define SETTING_BTNPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class setting_btnView;

class setting_btnPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    setting_btnPresenter(setting_btnView& v);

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

    virtual ~setting_btnPresenter() {}

    int getBacklightLevel() const;
    void setBacklightLevel(int level);

private:
    setting_btnPresenter();

    setting_btnView& view;
};

#endif // SETTING_BTNPRESENTER_HPP
