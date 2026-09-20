#include "console_input.h"
#include <conio.h>

KeyboardPoller::KeyboardPoller() : _impl(std::make_unique<Impl>()) {}
KeyboardPoller::~KeyboardPoller() {}

struct KeyboardPoller::Impl{};

std::optional<int> KeyboardPoller::poll() {
	if (_kbhit())
		return _getch();
	return std::nullopt;
}