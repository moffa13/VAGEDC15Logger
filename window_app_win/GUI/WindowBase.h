#pragma once

#include <Windows.h>
#include <string>

#include <unordered_map>
#include <functional>

struct WidgetAction {
	uint16_t requestedAction;
	std::function<void()> action;
};

class WindowBase {
public:
	WindowBase(std::string title);
	void create(LPCWSTR className, HINSTANCE hInstance, int nCmdShow);
	WidgetAction* findByIDC(uint16_t IDC);
private:
	std::string _title;
protected:
	HWND _hwnd;
	void addButton(std::string_view text, int x, int y, int w, int h, uint16_t requestedAction, std::function<void()> onClickAction);
	uint16_t _currentIDC = 1001;
	std::unordered_map<uint16_t, WidgetAction> _registeredElems;
};