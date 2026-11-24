#ifndef SCREEN1VIEW_HPP
#define SCREEN1VIEW_HPP

#include <gui_generated/screen1_screen/Screen1ViewBase.hpp>
#include <gui/screen1_screen/Screen1Presenter.hpp>

class Screen1View : public Screen1ViewBase
{
public:
    Screen1View();
    virtual ~Screen1View() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
    /** Updates recycled scrollList1 item containers with the bitmap for itemIndex. */
    virtual void scrollList1UpdateItem(MenuItem& item, int16_t itemIndex);
protected:
    touchgfx::Callback<Screen1View, int16_t> scrollList1ItemSelectedCallback;
    /** Navigates to the sub-screen corresponding to the clicked scrollList1 item. */
    void scrollList1ItemSelectedHandler(int16_t itemSelected);
};

#endif // SCREEN1VIEW_HPP
