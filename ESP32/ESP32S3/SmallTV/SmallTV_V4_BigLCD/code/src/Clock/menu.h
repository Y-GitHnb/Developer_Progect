#pragma once
#include <stdint.h>

namespace Desk
{
	// Keep the face indices and EEPROM IDs independent of the displayed order.
	enum Theme : uint8_t
	{
		NetworkSetup = 0,
		Pond,
		Tide,
		Bird,
		Space,
		Raccoon
	};
	Theme selectMode(Theme saved, bool &selecting);
	struct Mode
	{
		Theme theme;
		const char *name;
	};
	constexpr Mode menu[] = {
		{Bird, "竹影听风"},
		{Pond, "荷塘游鱼"},
		{Tide, "月下鲸跃"},
		{Space, "星际漫游"},
		{Raccoon, "听雨小熊"},
		{NetworkSetup, "配网"}};
	constexpr int modeCount = sizeof(menu) / sizeof(menu[0]);
	constexpr int clockThemeCount = modeCount - 1;
	static_assert(Raccoon + 1 == modeCount, "Check menu mapping");
	static_assert(menu[clockThemeCount].theme == NetworkSetup, "NetworkSetup must be last");
	constexpr Theme defaultTheme = menu[0].theme;

	inline int menuIndex(Theme theme)
	{
		for (int i = 0; i < modeCount; ++i)
			if (menu[i].theme == theme)
				return i;
		return 0;
	}

	// Old values 5 and 6 refer to the astronaut and bamboo backgrounds.
	constexpr uint8_t rainSlot = 7;
	constexpr uint8_t persistedTheme(Theme theme)
	{
		return theme == Raccoon ? rainSlot : uint8_t(theme);
	}
	constexpr Theme savedTheme(uint8_t slot, uint8_t legacy)
	{
		return slot >= Pond && slot <= Space ? static_cast<Theme>(slot) :
			slot == rainSlot ? Raccoon : slot == 5 ? Space : slot == 6 ? Bird :
			legacy == 3 ? Space : defaultTheme;
	}
	constexpr uint32_t bannerMs = 5000;
}
