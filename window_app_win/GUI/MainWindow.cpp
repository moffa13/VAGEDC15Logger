#include "MainWindow.h"
#include "Utilities.h"
#include "Transport/FTDITransport.h"
#include <Windows.h>
#include <string>
#include <stdexcept>
#include <vector>
#include <commctrl.h>


void MainWindow::onCreate(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{

    _hwnd = hwnd;

    // Interface Combobox and its label
    _interfaceCombobox = CreateWindowExW(
        0,
        WC_COMBOBOXW,
        nullptr,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP |
        CBS_DROPDOWNLIST,
        20, 25, 300, 200,
        hwnd,
        nullptr,
        GetModuleHandleW(nullptr),
        nullptr
    );

    CreateWindowExW(
        0,
        L"STATIC",
        L"Interface :",
        WS_CHILD | WS_VISIBLE,
        20, 5, 300, 20,
        hwnd,
        nullptr,
        GetModuleHandleW(nullptr),
        nullptr
    );

    addButton("Connect to Interface", 20, 50, 300, 200, BN_CLICKED, [this]() {
        MessageBox(_hwnd, L"It's working!", L"Working", MB_ICONINFORMATION | MB_OK);
    });

    // Log file
    _logFileEdit = CreateWindowEx(
        0,
        L"EDIT",
        nullptr,
        WS_CHILD | WS_VISIBLE,
        325, 5, 300, 20,
        hwnd,
        nullptr,
        GetModuleHandleW(nullptr),
        nullptr

    );

    addButton("Select log file", 630, 5, 120, 20, BN_CLICKED, [this]() {
        OPENFILENAMEW ofn;       // common dialog box structure
        wchar_t szFile[260];       // buffer for file name
        HANDLE hf;              // file handle

        // Initialize OPENFILENAME
        ZeroMemory(&ofn, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = _hwnd;
        ofn.lpstrFile = szFile;
        // Set lpstrFile[0] to '\0' so that GetOpenFileName does not
        // use the contents of szFile to initialize itself.
        ofn.lpstrFile[0] = '\0';
        ofn.nMaxFile = sizeof(szFile);
        ofn.lpstrFilter = L"All\0*.*\0Text\0*.TXT\0";
        ofn.nFilterIndex = 1;
        ofn.lpstrFileTitle = NULL;
        ofn.nMaxFileTitle = 0;
        ofn.lpstrInitialDir = NULL;
        ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

        // Display the Open dialog box.

        if (GetOpenFileName(&ofn) == TRUE) {
            SetWindowText(_logFileEdit, szFile);
        }
    });

    refreshInterfaces();

}


void MainWindow::fillCombo(HWND combobox, const std::vector<std::string>& elems) {
    for (const auto& elem : elems) {
        SendMessageW(combobox, CB_ADDSTRING, 0,
            reinterpret_cast<LPARAM>(Utilities::toWide(elem).c_str()));
    }
}

void MainWindow::refreshInterfaces() {
    SendMessageW(_interfaceCombobox, CB_RESETCONTENT, 0, 0);
    SendMessageW(
        _interfaceCombobox,
        CB_ADDSTRING,
        0,
        reinterpret_cast<LPARAM>(L"<Select an interface>")
    );
    fillCombo(_interfaceCombobox, FTDITransport::devices());
    SendMessageW(
        _interfaceCombobox,
        CB_SETCURSEL,
        0,
        0
    );
}