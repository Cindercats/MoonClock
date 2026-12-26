#ifndef INBOX_H
#define INBOX_H

#include "Config.h"

// Where the web server and the main loop meet. They run at the same time, so neither may
// touch the other's data directly. No Arduino code, so it can be tested.
//
//   The web server changes the copy of the settings kept here, and leaves requests.
//   The main loop collects both between frames. It is the only code that changes the
//   settings being drawn, so a half-finished save can never be seen.
//   The main loop also leaves its status here for the web page to read.
//
// Every function takes the lock for a moment only. Do not call one from inside changeSettings.

enum Request { ASK_POWER, ASK_TIMER, ASK_DEMO, ASK_RESTART, ASK_RESET, REQUEST_COUNT };

// What the main loop collected. If something was asked twice, the last one counts.
struct Requests {
    bool asked[REQUEST_COUNT] = {};
    long value[REQUEST_COUNT] = {};
};

struct ClockStatus {
    bool on = true;        // false = switched off or outside the operating hours
    long timerLeft = 0;    // seconds, 0 = no timer
};

template <class Lock>
class Inbox {
public:
    // Call once at start-up with the settings that were loaded
    void begin(const ConfigSettings &loaded) {
        Hold hold(lock);
        latest = loaded;
        changed = false;
    }

    // --- for the web server and background tasks ---

    // The newest settings, including any the main loop has not collected yet
    ConfigSettings settings() {
        Hold hold(lock);
        return latest;
    }

    // Runs change(settings) on the newest settings. The main loop then collects and saves them
    template <class Change>
    void changeSettings(Change change) {
        Hold hold(lock);
        change(latest);
        changed = true;
    }

    void ask(Request what, long value = 0) {
        Hold hold(lock);
        waiting.asked[what] = true;
        waiting.value[what] = value;
    }

    // Seconds left on the timer, counting one that has been asked for but not collected
    long timerLeft() {
        Hold hold(lock);
        return waiting.asked[ASK_TIMER] ? waiting.value[ASK_TIMER] : status.timerLeft;
    }

    bool isOn() {
        Hold hold(lock);
        return status.on;
    }

    // --- for the main loop only ---

    // Takes everything waiting, all at once. Returns true if config was changed
    bool collect(ConfigSettings &config, Requests &requests) {
        Hold hold(lock);
        requests = waiting;
        waiting = Requests();
        if (!changed) return false;
        config = latest;
        changed = false;
        return true;
    }

    void publish(const ClockStatus &now) {
        Hold hold(lock);
        status = now;
    }

private:
    struct Hold {
        Lock &lock;
        explicit Hold(Lock &l) : lock(l) { lock.lock(); }
        ~Hold() { lock.unlock(); }
    };
    Lock lock;
    ConfigSettings latest = {};
    bool changed = false;
    Requests waiting;
    ClockStatus status;
};

#endif
