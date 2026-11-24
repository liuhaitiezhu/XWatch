#ifndef TIMER_BTNVIEW_HPP
#define TIMER_BTNVIEW_HPP

#include <gui_generated/timer_btn_screen/timer_btnViewBase.hpp>
#include <gui/timer_btn_screen/timer_btnPresenter.hpp>

class timer_btnView : public timer_btnViewBase
{
public:
    timer_btnView();
    virtual ~timer_btnView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
protected:
};

#endif // TIMER_BTNVIEW_HPP
