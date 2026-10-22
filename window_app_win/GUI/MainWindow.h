#pragma once

#include "GUI/WindowBase.h"

#include <Windows.h>
#include <string>
#include <vector>
#include <cstdint>

class MainWindow : public WindowBase {
public:
	using WindowBase::WindowBase;
		void onCreate(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
		void refreshInterfaces();
		void createButton();
		HWND _logFileEdit;
private:
		
		void fillCombo(HWND combobox, const std::vector<std::string>& elems);
		HWND _interfaceCombobox;
};