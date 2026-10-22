#include "Utilities.h"
#include <string>


namespace Utilities
{

	std::wstring toWide(const std::string& str)
	{
		return std::wstring(str.begin(), str.end());
	}

}