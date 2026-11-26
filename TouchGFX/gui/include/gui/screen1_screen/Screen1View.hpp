#ifndef SCREEN1VIEW_HPP
#define SCREEN1VIEW_HPP

#include <gui_generated/screen1_screen/Screen1ViewBase.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>

class Screen1View : public Screen1ViewBase
{
public:
    Screen1View();
    void setupScreen() override;
    void handleClickEvent(const touchgfx::ClickEvent& event) override;
    void scrollList1UpdateItem(MenuItem& item, int16_t itemIndex) override;

private:
    int16_t menuItemAt(int16_t x, int16_t y);
    void scrollList1ItemSelectedHandler(int16_t itemSelected);//点选表项的处理

    touchgfx::Callback<Screen1View, int16_t> scrollList1ItemSelectedCallback;
    int16_t pressedMenuItem = -1;
};

#endif // SCREEN1VIEW_HPP
