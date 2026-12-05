# Platform independent tests (run on Linux or Haiku): make -C tests test
CXX ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra
# The coding standards ask for C++ casts.
STRICT = -Wold-style-cast -Werror=old-style-cast
CC ?= cc
MD4C = ../third_party/md4c

all: markdown_test rtf_test spell_test file_type_test highlight_test tidy_test

%.o: $(MD4C)/%.c
	$(CC) -O1 -Wall -c -o $@ $<

markdown_test: markdown_test.cpp ../src/MarkdownHtml.cpp ../src/MarkdownHtml.h md4c.o md4c-html.o entity.o
	$(CXX) $(CXXFLAGS) $(STRICT) -I$(MD4C) -o $@ markdown_test.cpp ../src/MarkdownHtml.cpp md4c.o md4c-html.o entity.o

rtf_test: rtf_test.cpp ../src/Rtf.cpp ../src/Rtf.h ../src/RtfHtml.cpp ../src/RtfHtml.h
	$(CXX) $(CXXFLAGS) $(STRICT) -o $@ rtf_test.cpp ../src/Rtf.cpp ../src/RtfHtml.cpp

spell_test: spell_test.cpp ../src/Spell.cpp ../src/Spell.h
	$(CXX) $(CXXFLAGS) $(STRICT) -o $@ spell_test.cpp ../src/Spell.cpp

file_type_test: file_type_test.cpp ../src/FileType.cpp ../src/FileType.h
	$(CXX) $(CXXFLAGS) $(STRICT) -o $@ file_type_test.cpp ../src/FileType.cpp

highlight_test: highlight_test.cpp ../src/Highlight.cpp ../src/Highlight.h ../src/FileType.cpp ../src/FileType.h
	$(CXX) $(CXXFLAGS) $(STRICT) -O1 -o $@ highlight_test.cpp ../src/Highlight.cpp ../src/FileType.cpp

tidy_test: tidy_test.cpp ../src/Tidy.cpp ../src/Tidy.h ../src/Highlight.cpp ../src/FileType.cpp
	$(CXX) $(CXXFLAGS) $(STRICT) -O1 -o $@ tidy_test.cpp ../src/Tidy.cpp ../src/Highlight.cpp ../src/FileType.cpp

style:
	python3 check_style.py

test: style all
	./markdown_test
	./rtf_test
	./spell_test
	./file_type_test
	./highlight_test
	./tidy_test

clean:
	rm -f markdown_test rtf_test spell_test file_type_test highlight_test tidy_test *.o

.PHONY: all style test clean
