#ifndef NETWORK_H
#define NETWORK_H

#include "Config.h"

void loadConfig(ConfigSettings &config);
void saveConfig(const ConfigSettings &config);
void initWiFi(const ConfigSettings &config);
void initWebServer();  // reads and changes the settings through the Inbox (ClockInbox.h)
void eraseConfig();  // wipes every saved setting, including Wi-Fi

#endif
