#ifndef ATOMOSPHERIC_PRESSUREVIEW_HPP
#define ATOMOSPHERIC_PRESSUREVIEW_HPP

#include <gui_generated/atomospheric_pressure_screen/atomospheric_pressureViewBase.hpp>
#include <gui/atomospheric_pressure_screen/atomospheric_pressurePresenter.hpp>

class atomospheric_pressureView : public atomospheric_pressureViewBase
{
public:
    atomospheric_pressureView();
    virtual ~atomospheric_pressureView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
protected:
};

#endif // ATOMOSPHERIC_PRESSUREVIEW_HPP
