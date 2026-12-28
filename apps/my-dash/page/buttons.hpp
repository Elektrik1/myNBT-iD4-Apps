// SPDX-License-Identifier: GPL-3.0-only
// the flap and drive buttons: a press picks the next setting, which one run of nbt_switch sends once the presses rest
#ifndef APPS_MY_DASH_PAGE_BUTTONS_HPP
#define APPS_MY_DASH_PAGE_BUTTONS_HPP
#include "apps/my-dash/home.h"
#include "apps/my-dash/page/outcome.hpp"
#include "apps/my-dash/ram_files.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

namespace dash {
// flap: 0 automatic, 1 open, 2 closed; drive: 0 4WD, 1 2WD, 2 Sport, as nbt_switch takes them
class Buttons {
public:
    enum Which { flap_button, drive_button, both };
    enum Fault { none, failed, engine_off, not_set_up };
    enum { rest_ms = 1500, deadline_ms = 8000, fault_ms = 6000 };

    Buttons() : flight_(both), value_(0), forced_(-1) { forget(); }

    // the page was left: nothing that has not been sent goes out later
    void forget() {
        flight_ = both;
        for (unsigned i = 0; i < both; ++i) wanted_[i] = -1, due_[i] = fault_at_[i] = 0, fault_[i] = none;
    }
    // what the flap was last told; -1 when nobody knows
    int forced() const { return forced_; }
    void lost() { forced_ = -1; }
    // the setting on its way, -1 for none
    int coming(unsigned i) const { return wanted_[i] >= 0 ? wanted_[i] : flight_ == i ? value_ : -1; }
    Fault fault(unsigned i, uint64_t now) const { return now - fault_at_[i] < fault_ms ? fault_[i] : none; }

    // the tool behind the button was not chosen at the install: nothing is sent
    void refuse(unsigned i, uint64_t now) { fail(i, now, not_set_up); }

    // mode: what the transfer case reports, -1 unknown
    void press(unsigned i, uint64_t now, int mode, bool runs) {
        fault_[i] = none;
        if (i == drive_button && (!runs || mode < 0)) {
            fail(i, now, runs ? failed : engine_off);
            return;
        }
        const int is = flight_ == i ? value_ : i == drive_button ? mode : forced_;
        const int from = coming(i) >= 0 ? coming(i) : is;
        // the flap: open, closed, automatic. The drive: Sport comes before 2WD
        const int next = i == drive_button ? (from + 2) % 3 : from < 0 ? 1 : (from + 1) % 3;
        wanted_[i] = next == is ? -1 : next;
        due_[i] = now + rest_ms;
    }

    const char* const* task(uint64_t now) {
        if (flight_ != both) return 0;
        for (unsigned i = 0; i < both; ++i) {
            if (wanted_[i] < 0 || now < due_[i]) continue;
            flight_ = i;
            value_ = wanted_[i];
            wanted_[i] = -1;
            digit_[0] = '0' + value_;
            digit_[1] = 0;
            starts(now);
            args_[0] = DASH_HOME "/nbt_switch";
            args_[1] = i == drive_button ? "drive" : "flap";
            args_[2] = digit_;
            args_[3] = until_;
            args_[4] = id_;
            args_[5] = 0;
            return args_;
        }
        return 0;
    }
    void starts(uint64_t now) {
        snprintf(until_, sizeof until_, "%llu", static_cast<unsigned long long>(now + deadline_ms));
        snprintf(id_, sizeof id_, "%llu", static_cast<unsigned long long>(now));
    }
    // the button the run was for; outcome is for the log
    unsigned ended(uint64_t now, bool ran, char* outcome, size_t size) {
        const unsigned i = flight_;
        flight_ = both;
        if (i == both) return i;
        if (ran) readOutcome(RAM3_DASH_OUTCOME, id_, outcome, size);
        else snprintf(outcome, size, "not-run");
        const bool done = !strcmp(outcome, "done");
        if (i == flap_button) forced_ = done ? value_ : -1;
        if (!done) fail(i, now, !strcmp(outcome, "engine-off") ? engine_off : failed);
        return i;
    }
    int value() const { return value_; }
    bool worked(unsigned i) const { return i < both && fault_[i] == none; }

private:
    void fail(unsigned i, uint64_t now, Fault why) {
        fault_[i] = why;
        fault_at_[i] = now;
        wanted_[i] = -1;
    }
    unsigned flight_;
    int value_, forced_, wanted_[both];
    uint64_t due_[both], fault_at_[both];
    Fault fault_[both];
    char digit_[2], until_[24], id_[24];
    const char* args_[6];
};
}
#endif
