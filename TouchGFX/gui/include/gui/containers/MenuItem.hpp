#ifndef MENUITEM_HPP
#define MENUITEM_HPP

#include <gui_generated/containers/MenuItemBase.hpp>
#include <touchgfx/Bitmap.hpp>

class MenuItem : public MenuItemBase
{
public:
    MenuItem();
    virtual ~MenuItem() {}

    virtual void initialize();
    /** Updates the item icon bitmap and invalidates it for redraw. */
    void setBitmap(touchgfx::BitmapId bitmapId);
protected:
};

#endif // MENUITEM_HPP
