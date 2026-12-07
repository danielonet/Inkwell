# Platform independent tests (run on Linux or Haiku): make -C tests test
CXX ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra
# The coding standards ask for C++ casts.
STRICT = -Wold-style-cast -Werror=old-style-cast
CC ?= cc
MD4C = ../third_party/md4c
TESTS = markdown_test rtf_test spell_test file_type_test highlight_test tidy_test manual_test text_facts_test paged_text_test tab_budget_test text_search_test
# The sources without Haiku headers, and the share of their lines the tests must run.
PORTABLE = FileType HelpTopics Highlight Manual MarkdownHtml PagedText Rtf RtfHtml Spell TabBudget \
	TextFacts TextSearch Tidy
MINIMUM_COVERAGE = 90

all: $(TESTS)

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

text_facts_test: text_facts_test.cpp ../src/TextFacts.cpp ../src/TextFacts.h
	$(CXX) $(CXXFLAGS) $(STRICT) -o $@ text_facts_test.cpp ../src/TextFacts.cpp

paged_text_test: paged_text_test.cpp ../src/PagedText.cpp ../src/PagedText.h
	$(CXX) $(CXXFLAGS) $(STRICT) -o $@ paged_text_test.cpp ../src/PagedText.cpp

tab_budget_test: tab_budget_test.cpp ../src/TabBudget.cpp ../src/TabBudget.h
	$(CXX) $(CXXFLAGS) $(STRICT) -o $@ tab_budget_test.cpp ../src/TabBudget.cpp

text_search_test: text_search_test.cpp ../src/TextSearch.cpp ../src/TextSearch.h
	$(CXX) $(CXXFLAGS) $(STRICT) -o $@ text_search_test.cpp ../src/TextSearch.cpp

MANUAL = ../src/Manual.cpp ../src/HelpTopics.cpp ../src/FileType.cpp ../src/Highlight.cpp \
	../src/Tidy.cpp ../src/MarkdownHtml.cpp

manual_test: manual_test.cpp $(MANUAL) $(MANUAL:.cpp=.h) md4c.o md4c-html.o entity.o
	$(CXX) $(CXXFLAGS) $(STRICT) -O1 -I$(MD4C) -o $@ manual_test.cpp $(MANUAL) md4c.o md4c-html.o entity.o

# The generator and the manual must build.
manual:
	$(MAKE) -C ../help

style:
	python3 check_style.py

test: style all manual
	./markdown_test
	./rtf_test
	./spell_test
	./file_type_test
	./highlight_test
	./tidy_test
	./manual_test
	./text_facts_test
	./paged_text_test
	./tab_budget_test
	./text_search_test

# Builds the tests again, instrumented, in coverage/.
coverage: md4c.o md4c-html.o entity.o
	rm -rf coverage
	mkdir coverage
	for name in $(PORTABLE); do \
		$(CXX) $(CXXFLAGS) --coverage -I$(MD4C) -c -o coverage/$$name.o ../src/$$name.cpp || exit 1; \
	done
	for test in $(TESTS); do \
		$(CXX) $(CXXFLAGS) --coverage -I$(MD4C) -o coverage/$$test $$test.cpp \
			$(PORTABLE:%=coverage/%.o) $^ && ./coverage/$$test || exit 1; \
	done
	python3 check_coverage.py coverage $(MINIMUM_COVERAGE) $(PORTABLE)

clean:
	rm -f $(TESTS) *.o
	rm -rf coverage

.PHONY: all manual style test coverage clean
