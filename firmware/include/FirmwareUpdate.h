#ifndef FIRMWARE_UPDATE_H
#define FIRMWARE_UPDATE_H

#include <ESPAsyncWebServer.h>

// Wireless firmware update from the web page (FirmwareUpdate.cpp).
//   POST /firmware    the new program, as a file upload; the password goes in the X-Update-Password header
//   POST /updatepw    sets or changes the update password (current, new)
void initFirmwareUpdate(AsyncWebServer &server);
bool updatePasswordSet();

#endif
