#pragma once

#include <M5Unified.h>

namespace FmRadioMode {

void start();
void stop();
void stopStream();
void update();
void draw(M5Canvas& canvas);
void drawBar(M5Canvas& canvas);
void getStatusLine(char* buf, size_t size);
bool isRunning();
bool isPlaying();
bool isBusy();
const char* statusText();

}  // namespace FmRadioMode
