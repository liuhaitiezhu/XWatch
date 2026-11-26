#include <gui/setting_btn_screen/setting_btnView.hpp>

setting_btnView::setting_btnView()
    : backlightLevelCallback(this, &setting_btnView::backlightLevelChanged)
{

}

void setting_btnView::setupScreen()
{
    setting_btnViewBase::setupScreen();
    slider1.setValue(presenter->getBacklightLevel());
    slider1.setNewValueCallback(backlightLevelCallback);
}

void setting_btnView::tearDownScreen()
{
    setting_btnViewBase::tearDownScreen();
}

void setting_btnView::backlightLevelChanged(const touchgfx::Slider&, int level)
{
    presenter->setBacklightLevel(level);
}
