#include <gui/model/Model.hpp>
#include <gui/model/ModelListener.hpp>
#include <algorithm>

#if defined(STM32U575xx)
#include "bsp_gc9a01.h"
#endif

Model::Model() : modelListener(0)
{

}

void Model::tick()
{

}

int Model::getBacklightLevel() const
{
    return backlightLevel;
}

void Model::setBacklightLevel(int level)
{
    backlightLevel = std::max(0, std::min(level, 100));
#if defined(STM32U575xx)
    GC9A01_SetBacklightPercent(static_cast<uint8_t>(backlightLevel));
#endif
}
