// Host test: g++ -std=c++11 test/rotary_test.cpp -o rotary_test
#include "../lib/Encoder/rotaryStep.h"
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
}
