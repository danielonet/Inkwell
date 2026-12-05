#!/bin/awk -f
# Counts the words of its input.
BEGIN { total = 0 }
{
	for (i = 1; i <= NF; i++)
		total++
}
END { printf "%d words\n", total }
