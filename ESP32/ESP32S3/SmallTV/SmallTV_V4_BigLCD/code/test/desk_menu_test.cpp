// Host test: g++ -std=c++11 test/desk_menu_test.cpp -o desk_menu_test
#include "../src/Clock/menu.h"
#include "../src/Encoder/rotaryStep.h"
#include <cassert>
#include <cstring>

int main()
{
	using namespace Desk;
	const Theme order[] = {Bird, Pond, Tide, Space, Raccoon, NetworkSetup};
	const char *names[] = {"竹影听风", "荷塘游鱼", "月下鲸跃", "星际漫游", "听雨小熊", "配网"};
	const uint8_t slots[] = {3, 1, 2, 4, 7};
	static_assert(modeCount == 6, "Five faces and network setup");
	for (int i = 0; i < modeCount; ++i)
	{
		assert(menu[i].theme == order[i]);
		assert(std::strcmp(menu[i].name, names[i]) == 0);
		assert(menuIndex(order[i]) == i);
		assert(rotaryIndex(i, 1, modeCount) == (i+1)%6);
		assert(rotaryIndex(i, -1, modeCount) == (i+5)%6);
		if (i < 5)
		{
			assert(persistedTheme(menu[i].theme) == slots[i]);
			assert(savedTheme(slots[i], 0xff) == order[i]);
		}
	}
	assert(savedTheme(0xff, 0xff) == Bird);
	assert(savedTheme(0xff, 3) == Space);
	assert(savedTheme(5, 0) == Space);
	assert(savedTheme(6, 0) == Bird);
}
