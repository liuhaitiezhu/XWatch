#ifndef BATTERY_MONITORVIEW_HPP
#define BATTERY_MONITORVIEW_HPP

#include <gui_generated/battery_monitor_screen/battery_monitorViewBase.hpp>
#include <gui/battery_monitor_screen/battery_monitorPresenter.hpp>

class battery_monitorView : public battery_monitorViewBase
{
public:
    battery_monitorView();
    virtual ~battery_monitorView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
protected:
};

#endif // BATTERY_MONITORVIEW_HPP
