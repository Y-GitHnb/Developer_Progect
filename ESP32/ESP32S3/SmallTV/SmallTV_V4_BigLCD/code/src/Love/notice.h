#pragma once
#include "panel.h"
#include "loveLink.h"

namespace Cards
{
	inline int stickerFor(Signal signal)
	{
		constexpr int stickers[]={3,4,5,6,7,3,8};
		static_assert(sizeof(stickers)/sizeof(*stickers)==OffWork-Miss+1,"Missing sticker");
		return signal>=Miss && signal<=OffWork ? stickers[signal-Miss] : -1;
	}

	// Keep the artwork with the message. The selected page and LED effect can
	// both change while we wait for a receipt.
	struct Notice
	{
		Page owner;
		Signal item;

		explicit Notice(Page page) : owner(page), item(Hello) {}
		explicit Notice(Signal signal) :
			owner(signal>=RpsRock && signal<=DiceRoll ? Game : Mail), item(signal) {}

		void apply(View &v) const
		{
			v.popup=true;
			v.page=owner;
			v.sticker=stickerFor(item);
			v.choice=owner==Mail && item>=Rose && item<=Gold ? 7+int(item-Rose) : 0;
			v.editing=false;
		}
	};
}
