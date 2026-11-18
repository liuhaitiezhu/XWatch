#ifndef MOCK_GENERATED_HAL_HPP
#define MOCK_GENERATED_HAL_HPP
#include <cstdint>
#include <cstring>
#include <touchgfx/hal/HAL.hpp>
#include <touchgfx/hal/OSWrappers.hpp>
#include <touchgfx/hal/Types.hpp>
extern uint16_t mock_framebuffer[240 * 240];
namespace touchgfx {
struct DMA_Interface {};
struct TouchController {};
struct LCD { uint16_t stride = 480U; uint16_t framebufferStride() const { return stride; } };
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
    virtual void backPorchExited();
    virtual bool beginFrame() { return true; }
    virtual void endFrame() { touchgfx::OSWrappers::signalRenderingDone(); }
    virtual void flushFrameBuffer() {}
    virtual void flushFrameBuffer(const touchgfx::Rect &) {}
    virtual bool blockCopy(void *dst, const void *src, uint32_t n) { std::memcpy(dst,src,n); return true; }
protected:
    touchgfx::LCD &lcd() { return display; }
    virtual uint16_t *getTFTFrameBuffer() const { return mock_framebuffer; }
    virtual void setTFTFrameBuffer(uint16_t *) {}
};
#endif
