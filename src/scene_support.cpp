// scene_support.cpp
// Frees and restores canvas sprite RAM around blocking TLS/HTTP calls so the
// SSL handshake can allocate the large contiguous block it needs on Cardputer.
// mainCanvas uses a static buffer (setBuffer), so only topBar and bottomBar
// are dynamically allocated and need to be released.
#include "ui/display.h"

void releaseSceneForNetwork() {
    Display::getTopBar().deleteSprite();
    Display::getBottomBar().deleteSprite();
}

void restoreSceneAfterNetwork() {
    auto& top = Display::getTopBar();
    top.setColorDepth(8);
    top.createSprite(DISPLAY_W, TOP_BAR_H);
    top.setTextSize(1);

    auto& bot = Display::getBottomBar();
    bot.setColorDepth(8);
    bot.createSprite(DISPLAY_W, BOTTOM_BAR_H);
    bot.setTextSize(1);
}
