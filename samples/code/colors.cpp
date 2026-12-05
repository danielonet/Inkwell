/*
 * A short program to look at.
 */
#include <stdio.h>
#include <string>

#define LIMIT 10

class Counter {
public:
	explicit Counter(int start) : fValue(start) {}
	int Next() { return ++fValue; }

private:
	int fValue;
};

int
main()
{
	Counter counter(0);
	std::string label = "count:\t";
	for (int i = 0; i < LIMIT; i++)
		printf("%s%d\n", label.c_str(), counter.Next());	// prints 1 to 10
	return true ? 0 : 0x1F;
}
