// Host test: g++ -std=c++11 test/rotary_test.cpp -o rotary_test
#include "../src/Encoder/rotaryStep.h"
#include <cassert>
#include <initializer_list>

int main()
{
	for (int n : {2, 3, 6})
	{
		for (int start = 0; start < n; ++start)
			for (int d = -120; d <= 120; ++d)
				assert(rotaryIndex(start, d, n) == (start + d + 120) % n);
	}
	assert(rotaryDelta(0, 0xffffffffu) == 1);
	assert(rotaryDelta(0xffffffffu, 0) == -1);

	RotaryDecoder decoder;
	auto turn = [&](std::initializer_list<int> sequence) {
		int sum = 0;
		for (int state : sequence)
			sum += decoder.sample(state);
		return sum;
	};
	assert(turn({3, 1, 0, 2, 3}) == 1);
	assert(turn({2, 0, 1, 3}) == -1);
	assert(turn({1, 3, 1, 0, 1, 0, 2, 0, 2, 3, 2, 3}) == 1);
	assert(turn({1, 0, 1, 3}) == 0);
	assert(turn({0, 3}) == 0 && decoder.invalid == 2);
	assert(turn({1, 2, 3}) == 1 && decoder.invalid == 3);
	assert(turn({3, 0, 1, 3}) == -1 && decoder.invalid == 4);
	decoder.begin(1);
	assert(turn({0, 2, 3}) == 1);
	decoder.begin(1);
	assert(turn({3}) == 0);
	for (int i = 0; i < 10000; ++i)
	{
		assert(turn({1, 0, 2, 3, 1, 0, 2, 3}) == 2);
		assert(turn({2, 0, 1, 3, 2, 0, 1, 3}) == -2);
	}
	assert(decoder.invalid == 0);

	RotaryButton button;
	assert(!button.update(true, 10, 25));
	assert(!button.update(false, 14, 25));
	assert(!button.update(true, 18, 25));
	assert(button.update(true, 43, 25) && button.down);
	assert(!button.update(false, 0xfffffff0u, 25) && button.releasing());
	assert(!button.update(false, 8, 25) && button.releasing());
	assert(button.update(false, 9, 25) && !button.down && !button.releasing());
	assert(!button.update(false, 42, 25));
}
