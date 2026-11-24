#ifndef BULETOOTHVIEW_HPP
#define BULETOOTHVIEW_HPP

#include <gui_generated/buletooth_screen/buletoothViewBase.hpp>
#include <gui/buletooth_screen/buletoothPresenter.hpp>

class buletoothView : public buletoothViewBase
{
public:
    buletoothView();
    virtual ~buletoothView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
protected:
};

#endif // BULETOOTHVIEW_HPP
