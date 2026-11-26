#ifndef MOCK_TOUCHGFX_HAL_HPP
#define MOCK_TOUCHGFX_HAL_HPP

#include <cstdint>

namespace touchgfx {
class HAL {
public:
    static HAL *instance;
    uint32_t vsyncs = 0;
    void *animationStorage = nullptr;
    HAL() { instance = this; }
    virtual ~HAL() {}
    static HAL *getInstance() { return instance; }
    void vSync() { ++vsyncs; }
    void setAnimationStorage(void *storage) { animationStorage = storage; }
};
}

#endif
