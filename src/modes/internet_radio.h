#pragma once

#include <M5Unified.h>

namespace InternetRadioMode {

void start();
void stop();
void stopStream();
void update();
void draw(M5Canvas& canvas);
bool isRunning();
bool isPlaying();
const char* statusText();

}  // namespace InternetRadioMode
