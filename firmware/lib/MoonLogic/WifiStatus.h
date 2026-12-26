#ifndef WIFI_STATUS_H
#define WIFI_STATUS_H

// Decides what the ring shows as Wi-Fi comes and goes. No Arduino code, so it can be tested.
//
// Until the clock has been drawn once it needs Wi-Fi to find out the time, so the first LED
// flashes while it waits. After that it keeps time by itself: losing Wi-Fi changes nothing
// on the ring, and the IP number is only shown again if it is different.
enum RingView { VIEW_WAITING, VIEW_NUMBER, VIEW_CLOCK };

struct WifiStatus {
    bool clockDrawn = false;      // set once the clock has been drawn with the real time

    RingView update(bool connected, int ipNumber, unsigned long now, unsigned long numberMs) {
        if (connected && !wasConnected && (!clockDrawn || ipNumber != lastNumber)) {
            showingNumber = true;
            numberStart = now;
            lastNumber = ipNumber;
        }
        wasConnected = connected;
        if (!connected && !clockDrawn) {
            showingNumber = false;
            return VIEW_WAITING;
        }
        if (showingNumber && now - numberStart > numberMs) showingNumber = false;
        return showingNumber ? VIEW_NUMBER : VIEW_CLOCK;
    }

private:
    bool wasConnected = false, showingNumber = false;
    int lastNumber = -1;
    unsigned long numberStart = 0;
};

#endif
