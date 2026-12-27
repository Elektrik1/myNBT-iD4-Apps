// SPDX-License-Identifier: GPL-3.0-only
// which tuning tools the owner named at the install; a button without its tool sends nothing
#ifndef APPS_MY_DASH_CHOICES_HPP
#define APPS_MY_DASH_CHOICES_HPP
#include <fcntl.h>
#include <string.h>
#include <unistd.h>

namespace dash {
struct Choices {
    bool flap, drive;  // MHD+ for the exhaust flap, xDelete Live for the drive
    explicit Choices(bool f = false, bool d = false) : flap(f), drive(d) {}
};

// the file the Manager writes next to the channels, one line of JSON; a missing or odd one turns both off
inline Choices readChoices(const char* path) {
    char text[256];
    const int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return Choices();
    const ssize_t size = read(fd, text, sizeof text);
    close(fd);
    if (size <= 0 || size >= ssize_t(sizeof text)) return Choices();
    text[size] = 0;
    return Choices(strstr(text, "\"flap_control\":\"mhd\"") != NULL,
                   strstr(text, "\"drive_control\":\"xdelete\"") != NULL);
}
}
#endif
