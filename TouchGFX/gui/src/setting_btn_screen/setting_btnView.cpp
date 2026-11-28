#include <gui/setting_btn_screen/setting_btnView.hpp>

void setting_btnView::setupScreen()
{
    setting_btnViewBase::setupScreen();
    slider1.setValue(slider1.getMaxValue());
    slider1.setTouchable(false);
}
