#!/usr/bin/env python3
# Checks the mechanical rules of doc/coding-standards.md in src/, tests/ and tools/.

import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
C_HEADERS = ('assert.h', 'ctype.h', 'dirent.h', 'errno.h', 'math.h', 'stddef.h', 'stdint.h',
	'stdio.h', 'stdlib.h', 'string.h', 'strings.h', 'unistd.h')
THIRD_PARTY = ('JavaScriptCore/', 'md4c')
CASTS = re.compile(r'(?<![\w>])\((?:const )?(?:unsigned )?'
	r'(?:int|char|long|short|float|double|unsigned|size_t|ssize_t|off_t|'
	r'u?int(?:8|16|32|64)(?:_t)?|status_t|FileType|ViewMode|SyntaxKind)(?: ?\*+)?\)\s*[\w(\'"&*!~-]')
BRITISH = re.compile(r'colour|behaviour|\bgrey\b|\bcentre', re.IGNORECASE)

failures = []


def fail(path, number, what):
	failures.append('%s:%d: %s' % (os.path.relpath(path, ROOT), number, what))


def strip_literals(line):
	line = re.sub(r'"(?:\\.|[^"\\])*"', '""', line)
	line = re.sub(r"'(?:\\.|[^'\\])*'", "''", line)
	return line.split('//')[0]


# The place of an include in the order of groups.
def group(include):
	name = include[1:-1]
	if include[0] == '"':
		return 3 if name.startswith(THIRD_PARTY) else 4
	if name.startswith(THIRD_PARTY):
		return 3
	if name in C_HEADERS or name.startswith('sys/'):
		return 0
	return 1 if '.' not in name else 2


def check_includes(path, lines):
	found = [(i, m.group(1)) for i, line in enumerate(lines)
		for m in [re.match(r'#include ([<"][^>"]+[>"])', line)] if m]
	base = os.path.basename(path)
	if path.endswith('.cpp') and os.path.exists(path[:-4] + '.h'):
		own = '"%s.h"' % base[:-4]
		if not found or found[0][1] != own:
			fail(path, 1, 'own header must be included first')
		found = found[1:]
	previous = None
	for number, include in found:
		key = (group(include), include[1:-1].lower())
		if previous is not None:
			blank = any(lines[i] == '' for i in range(previous[0] + 1, number))
			if key[0] < previous[1][0]:
				fail(path, number + 1, 'include group out of order')
			elif key[0] > previous[1][0] and not blank:
				fail(path, number + 1, 'blank line missing between groups')
			elif key[0] == previous[1][0] and key[1] < previous[1][1]:
				fail(path, number + 1, 'includes not sorted')
		previous = (number, key)


def check_header(path, lines):
	guard = re.sub(r'(?<=[a-z])(?=[A-Z])', '_',
		os.path.basename(path)[:-2]).upper() + '_H'
	expected = ['#ifndef ' + guard, '#define ' + guard, '', '']
	if lines[4:8] != expected:
		fail(path, 5, 'expected guard %s and two blank lines' % guard)
	if lines[-3:] != ['', '', '#endif\t// ' + guard]:
		fail(path, len(lines), 'expected two blank lines before #endif')
	for i, line in enumerate(lines):
		if re.match(r'(class|struct) \w+[^;]*\{', line):
			above = i - 1
			while above > 0 and lines[above].startswith('template'):
				above -= 1
			if not lines[above].endswith('*/'):
				fail(path, i + 1, 'class or struct without /*! comment */')


def check(path):
	with open(path, encoding='utf-8') as source:
		text = source.read()
	if not text.endswith('\n') or text.endswith('\n\n'):
		fail(path, 1, 'file must end with exactly one newline')
	lines = text.rstrip('\n').split('\n')
	raw = False
	blanks = 0
	for number, line in enumerate(lines, 1):
		if line != line.rstrip():
			fail(path, number, 'trailing white space')
		if len(line.expandtabs(4)) > 100:
			fail(path, number, 'longer than 100 columns')
		# Text inside raw strings is test data.
		inside = raw
		if 'R"(' in line:
			raw = ')"' not in line.split('R"(', 1)[1]
		elif raw and ')"' in line:
			raw = False
		if inside:
			continue
		if line.startswith(' ') and not line.startswith(' *'):
			fail(path, number, 'indented with spaces')
		code = strip_literals(line)
		if CASTS.search(code) and 'sizeof' not in code:
			fail(path, number, 'C-style cast')
		if re.search(r'\bnullptr\b', code):
			fail(path, number, 'use NULL')
		if BRITISH.search(line) and '/src/' in path:
			fail(path, number, 'use US English')
		if line == '}' and path.endswith('.cpp'):
			after = lines[number:number + 3]
			if len(after) == 3 and (after[0] != '' or after[1] != ''):
				fail(path, number, 'two blank lines after a function')
		blanks = blanks + 1 if line == '' else 0
		if blanks == 3:
			fail(path, number, 'more than two blank lines')
	if len(lines) > 5 and lines[3] == ' */' and path.endswith('.cpp'):
		if lines[4:6] != ['', ''] or lines[6] == '':
			fail(path, 5, 'two blank lines after the license comment')
	check_includes(path, lines)
	if path.endswith('.h'):
		check_header(path, lines)


for pattern in ('src/*.cpp', 'src/*.h', 'tests/*.cpp', 'tools/*.cpp'):
	for name in sorted(glob.glob(os.path.join(ROOT, pattern))):
		check(name)

for failure in failures:
	print(failure)
if failures:
	print('%d style problems' % len(failures))
	sys.exit(1)
print('Style check passed.')
