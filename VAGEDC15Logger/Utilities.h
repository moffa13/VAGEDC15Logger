#pragma once

#include <vector>
#include <string_view>
#include <cctype>
#include <string>

namespace Utilities
{


	template<typename Container, typename T>
	inline bool contains(const Container& vec, const T& elem)
	{

		return std::find(vec.begin(), vec.end(), elem) != vec.end();
	}


	std::string normalize(std::string_view s);
}