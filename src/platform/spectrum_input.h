// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <functional>
#include <map>
#include <istream>
#include <set>

namespace platform {
using KeyEvent = std::function<void(int physical, int logical, bool down)>;

class DeviceKeyboard {
public:
    DeviceKeyboard();
    ~DeviceKeyboard();
    bool available() const {
        return fd_ >= 0;
    }
    void poll(const KeyEvent& send, bool printedSymbols);
    int translate(int code, bool printedSymbols) const;
    static std::map<int, int> readSymbols(std::istream& in);

private:
    int fd_ = -1;
    std::map<int, int> symbols_;
    bool dropped_ = false;
};
} // namespace platform
