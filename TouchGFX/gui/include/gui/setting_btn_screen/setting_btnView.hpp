#ifndef SETTING_BTNVIEW_HPP
#define SETTING_BTNVIEW_HPP

#include <gui_generated/setting_btn_screen/setting_btnViewBase.hpp>
#include <gui/setting_btn_screen/setting_btnPresenter.hpp>

class setting_btnView : public setting_btnViewBase
{
public:
    void setupScreen() override;
};

#endif // SETTING_BTNVIEW_HPP
