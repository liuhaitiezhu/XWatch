#include <gui/setting_btn_screen/setting_btnView.hpp>
#include <gui/setting_btn_screen/setting_btnPresenter.hpp>

setting_btnPresenter::setting_btnPresenter(setting_btnView& v)
    : view(v)
{

}

void setting_btnPresenter::activate()
{

}

void setting_btnPresenter::deactivate()
{

}

int setting_btnPresenter::getBacklightLevel() const
{
    return model->getBacklightLevel();
}

void setting_btnPresenter::setBacklightLevel(int level)
{
    model->setBacklightLevel(level);
}
