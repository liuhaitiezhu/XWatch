#ifndef SETTING_BTNVIEW_HPP
#define SETTING_BTNVIEW_HPP

#include <gui_generated/setting_btn_screen/setting_btnViewBase.hpp>
#include <gui/setting_btn_screen/setting_btnPresenter.hpp>

class setting_btnView : public setting_btnViewBase
{
public:
    setting_btnView();
    virtual ~setting_btnView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
private:
    void backlightLevelChanged(const touchgfx::Slider& slider, int level);
    touchgfx::Callback<setting_btnView, const touchgfx::Slider&, int> backlightLevelCallback;
};

#endif // SETTING_BTNVIEW_HPP
