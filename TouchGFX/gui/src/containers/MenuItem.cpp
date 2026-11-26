#include <gui/containers/MenuItem.hpp>

MenuItem::MenuItem()
{

}

void MenuItem::initialize()
{
    MenuItemBase::initialize();
}

void MenuItem::setBitmap(touchgfx::BitmapId bitmapId)
{
    image1.setBitmap(touchgfx::Bitmap(bitmapId));
    image1.invalidate();//触发重绘
}
