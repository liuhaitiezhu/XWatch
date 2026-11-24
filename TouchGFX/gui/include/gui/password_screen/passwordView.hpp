#ifndef PASSWORDVIEW_HPP
#define PASSWORDVIEW_HPP

#include <gui_generated/password_screen/passwordViewBase.hpp>
#include <gui/password_screen/passwordPresenter.hpp>

class passwordView : public passwordViewBase
{
public:
    passwordView();
    virtual ~passwordView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
protected:
};

#endif // PASSWORDVIEW_HPP
