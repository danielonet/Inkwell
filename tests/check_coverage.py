#!/usr/bin/env python3
# Prints the line coverage of the portable sources and fails below the minimum.
# Used by "make coverage", after the instrumented tests have run.

import os
import re
import subprocess
import sys


def covered(directory, name):
	report = subprocess.run([os.environ.get('GCOV', 'gcov'), '-n', '-o',
		'%s/%s.o' % (directory, name), '../src/%s.cpp' % name],
		stdout=subprocess.PIPE, universal_newlines=True, check=True).stdout
	for path, percent in re.findall(r"File '(.*)'\nLines executed:([\d.]+)%", report):
		if os.path.basename(path) == name + '.cpp':
			return float(percent)
	sys.exit('No coverage data for %s.cpp' % name)


directory = sys.argv[1]
minimum = float(sys.argv[2])
low = []
for name in sys.argv[3:]:
	percent = covered(directory, name)
	print('%6.2f%%  %s.cpp' % (percent, name))
	if percent < minimum:
		low.append(name)

if low:
	sys.exit('Below %g%% line coverage: %s' % (minimum, ', '.join(low)))
print('Coverage check passed.')
