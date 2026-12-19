#ifndef NETWORK_H
#define NETWORK_H

#include "Config.h"

void loadConfig(ConfigSettings &config);
void saveConfig(ConfigSettings &config);
void initWiFi(ConfigSettings &config);
void initWebServer(ConfigSettings &config);
void eraseConfig();  // CHANGED: wipes every saved setting, including Wi-Fi

#endif
