#ifndef MOCK_GENERATED_HAL_HPP
#define MOCK_GENERATED_HAL_HPP
#include <cstdint>
#include <cstring>
#define RESTRICT
extern uint16_t mock_framebuffer[240 * 240];
namespace touchgfx {
struct Rect {
    int16_t x, y, width, height;
    Rect(int16_t a=0, int16_t b=0, int16_t c=0, int16_t d=0): x(a), y(b), width(c), height(d) {}
};
struct DMA_Interface {};
struct TouchController {};
struct LCD { uint16_t stride = 480U; uint16_t framebufferStride() const { return stride; } };
class HAL {
public:
    static HAL *instance;
    uint32_t vsyncs = 0;
    HAL() { instance = this; }
    virtual ~HAL() {}
    static HAL *getInstance() { return instance; }
    void vSync() { ++vsyncs; }
};
}
class TouchGFXGeneratedHAL : public touchgfx::HAL {
    touchgfx::LCD &display;
public:
    TouchGFXGeneratedHAL(touchgfx::DMA_Interface &, touchgfx::LCD &d,
                        touchgfx::TouchController &, uint16_t, uint16_t): display(d) {}
    virtual void initialize() {}
    virtual void disableInterrupts() {}
    virtual void enableInterrupts() {}
    virtual void configureInterrupts() {}
    virtual void enableLCDControllerInterrupt() {}
    virtual bool beginFrame() { return true; }
    virtual void endFrame() {}
    virtual void flushFrameBuffer() { flushFrameBuffer(touchgfx::Rect(0,0,240,240)); }
    virtual void flushFrameBuffer(const touchgfx::Rect &) {}
    virtual bool blockCopy(void *dst, const void *src, uint32_t n) { std::memcpy(dst,src,n); return true; }
protected:
    touchgfx::LCD &lcd() { return display; }
    virtual uint16_t *getTFTFrameBuffer() const { return mock_framebuffer; }
    virtual void setTFTFrameBuffer(uint16_t *) {}
};
#endif
