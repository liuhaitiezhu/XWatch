#ifndef HEART_RATEVIEW_HPP
#define HEART_RATEVIEW_HPP

#include <gui_generated/heart_rate_screen/heart_rateViewBase.hpp>
#include <gui/heart_rate_screen/heart_ratePresenter.hpp>

class heart_rateView : public heart_rateViewBase
{
public:
    heart_rateView();
    virtual ~heart_rateView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
protected:
};

#endif // HEART_RATEVIEW_HPP
