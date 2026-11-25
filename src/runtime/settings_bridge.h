// Between the menu's settings (save/settings.ini, FrontendSettings) and the
// command-line Options: at launch the file fills the options, then the
// command line wins, and the menu shows what came out of both
#pragma once
#include "options.h"

struct FrontendSettings;

extern const float BLOOM_STRENGTH[4];   // menu levels OFF, LOW, MEDIUM, HIGH -> Options::bloom
// ASPECT RATIO's 4:3, 16:9, 21:9 and 32:9 -> Options::max_aspect. "21:9" is
// 2.4: the ultrawide screens sold as 21:9 are 2.37 (2560x1080) to 2.4 (3840x1600)
extern const float ASPECT_RATIOS[4];
int aspect_setting(float max_aspect);   // the nearest of them

// The graphics, sound and display options the menu keeps (the controls and
// the gun are set by app.cpp: they live outside Options)
void options_from_settings(Options& o, const FrontendSettings& ini);
void settings_from_options(FrontendSettings& s, const Options& o);
