#include <gui/screen_screen/screenView.hpp>

screenView::screenView()
{
    if (image1.getParent() == &container)
    {
        scrollableContainer1.setWidthHeight(__background);
        remove(image1);
        scrollableContainer1.add(image1);
    }
}

void screenView::setupScreen()
{
    screenViewBase::setupScreen();
}

void screenView::tearDownScreen()
{
    screenViewBase::tearDownScreen();
}
