# Builds the user manual into en/: make -C help   (run by the root Makefile)
CXX ?= g++
CC ?= cc
MD4C = ../third_party/md4c
SRC = ../src
CODE = $(SRC)/Manual.cpp $(SRC)/HelpTopics.cpp $(SRC)/FileType.cpp $(SRC)/Highlight.cpp \
	$(SRC)/Tidy.cpp $(SRC)/MarkdownHtml.cpp
HEADERS = $(CODE:.cpp=.h)
OBJECTS = build/md4c.o build/md4c-html.o build/entity.o

all: build/make_help
	rm -rf en
	./build/make_help . ../artwork/inkwell-64.png en

build/%.o: $(MD4C)/%.c
	mkdir -p build
	$(CC) -O1 -c -o $@ $<

build/make_help: ../tools/make_help.cpp $(CODE) $(HEADERS) $(OBJECTS)
	mkdir -p build
	$(CXX) -std=c++11 -Wall -Wextra -O1 -I$(SRC) -I$(MD4C) -o $@ ../tools/make_help.cpp \
		$(CODE) $(OBJECTS)

clean:
	rm -rf build en

.PHONY: all clean
