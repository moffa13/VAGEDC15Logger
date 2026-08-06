#pragma once

#include <vector>

namespace Utilities
{


	template<typename Container, typename T>
	inline bool contains(const Container& vec, const T& elem)
	{

		return std::find(vec.begin(), vec.end(), elem) != vec.end();
	}
}