#include <Windows.h>
#include "WindowBase.h"
#include "Utilities.h"

#include <string>

#include <stdexcept>
#include <functional>
#include <string_view>


WindowBase::WindowBase(std::string title) : _title(std::move(title)) {}

void WindowBase::create(LPCWSTR className, HINSTANCE hInstance, int nCmdShow)
{

    CreateWindowExW(
        0,
        className,
        Utilities::toWide(_title).c_str(),
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        800, 600,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (!_hwnd)
        throw std::runtime_error{ "HWND not created" };

    ShowWindow(_hwnd, nCmdShow);
    UpdateWindow(_hwnd);

}

WidgetAction* WindowBase::findByIDC(uint16_t IDC)
{
    auto it = _registeredElems.find(IDC);
    return it != _registeredElems.end() ? &it->second : nullptr;
}


void WindowBase::addButton(std::string_view text, int x, int y, int w, int h, uint16_t requestedAction, std::function<void()> onClickAction) {
    uint16_t idc = _currentIDC++;
    _registeredElems.try_emplace(idc, requestedAction, std::move(onClickAction));
    CreateWindowEx(
        0,
        L"BUTTON",
        Utilities::toWide(std::string{text}).c_str(),
        WS_CHILD | WS_VISIBLE,
        x, y, w, h,
        _hwnd,
        (HMENU)idc,
        GetModuleHandleW(nullptr),
        nullptr
    );
}
