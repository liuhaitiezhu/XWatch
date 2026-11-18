#ifndef MOCK_TOUCHGFX_OSWRAPPERS_HPP
#define MOCK_TOUCHGFX_OSWRAPPERS_HPP

namespace touchgfx {
class OSWrappers {
    static bool vsync_pending;
public:
    static void signalVSync() { vsync_pending = true; }
    static void signalRenderingDone() { vsync_pending = false; }
    static bool isVSyncAvailable() { return vsync_pending; }
};
}

#endif
