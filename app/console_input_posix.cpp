#include "console_input.h"
#include <poll.h>
#include <termios.h>
#include <unistd.h>

struct KeyboardPoller::Impl {
    termios old{};
    bool restore = false;
};

KeyboardPoller::KeyboardPoller() : _impl(std::make_unique<Impl>()) {
    if (isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &_impl->old) == 0) {
        termios raw = _impl->old;
        raw.c_lflag &= ~(ICANON | ECHO);
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
        _impl->restore = true;
    }
}

std::optional<int> KeyboardPoller::poll() {
    if (!_impl->restore) return std::nullopt; 
    pollfd pfd{ STDIN_FILENO, POLLIN, 0 };
    if (::poll(&pfd, 1, 0) > 0) {
        unsigned char c;
        if (read(STDIN_FILENO, &c, 1) == 1) return c;
    }
    return std::nullopt;
}

KeyboardPoller::~KeyboardPoller() {
    if (_impl->restore) tcsetattr(STDIN_FILENO, TCSANOW, &_impl->old);
}