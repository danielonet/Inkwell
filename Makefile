## Inkwell - Haiku makefile using Haiku's makefile-engine.
## Build on Haiku with:  make   (binary lands in objects.*/Inkwell)

NAME = Inkwell
TYPE = APP
APP_MIME_SIG = application/x-vnd.Inkwell

SRCS = \
	src/main.cpp \
	src/MainWindow.cpp \
	src/SidebarView.cpp \
	src/SplashWindow.cpp \
	src/BarIcons.cpp \
	src/PrintText.cpp \
	src/DocumentInfoWindow.cpp \
	src/GoToLineWindow.cpp \
	src/EditBar.cpp \
	src/EditorView.cpp \
	src/FileActions.cpp \
	src/FileIcons.cpp \
	src/FileType.cpp \
	src/FindWindow.cpp \
	src/FormatBar.cpp \
	src/HelpFiles.cpp \
	src/HelpTopics.cpp \
	src/Highlight.cpp \
	src/LineNumberView.cpp \
	src/MarkdownHtml.cpp \
	src/MarkdownView.cpp \
	src/NameWindow.cpp \
	src/PagedText.cpp \
	src/PagedView.cpp \
	src/RichTextView.cpp \
	src/Rtf.cpp \
	src/RtfHtml.cpp \
	src/Settings.cpp \
	src/Spell.cpp \
	src/SpellService.cpp \
	src/TabBudget.cpp \
	src/TextFacts.cpp \
	src/TextSearch.cpp \
	src/Theme.cpp \
	src/Tidy.cpp \
	src/UnsupportedWindow.cpp \
	src/WebHost.cpp \
	third_party/md4c/entity.c \
	third_party/md4c/md4c.c \
	third_party/md4c/md4c-html.c

RDEFS = Inkwell.rdef

# localestub provides the Locale Kit catalog lookup used by B_TRANSLATE.
LIBS = be tracker translation localestub WebKitLegacy JavaScriptCore $(STDCPPLIBS)
LIBPATHS =
LOCAL_INCLUDE_PATHS = src third_party/md4c
# The web view's headers (haikuwebkit_devel) include private network headers.
# They are found from the develop folder: on 32-bit Haiku the headers folder of
# the x86 compiler is headers/x86, which has none.
SYSTEM_INCLUDE_PATHS = \
	$(shell findpaths -e B_FIND_PATH_DEVELOP_DIRECTORY headers/private/netservices) \
	$(shell findpaths -e B_FIND_PATH_DEVELOP_DIRECTORY headers/private/shared)

# Add language codes here once locales/<code>.catkeys exist, e.g. LOCALES = en
LOCALES =

OPTIMIZE := FULL
DEFINES =
WARNINGS = ALL
SYMBOLS :=
DEBUGGER :=
COMPILER_FLAGS = -std=c++11
LINKER_FLAGS =

## Include the makefile-engine
DEVEL_DIRECTORY := \
	$(shell findpaths -r "makefile_engine" B_FIND_PATH_DEVELOP_DIRECTORY)
include $(DEVEL_DIRECTORY)/etc/makefile-engine

# The user manual (help/en/) is built along with the program.
default: manual

manual:
	$(MAKE) -C help

.PHONY: manual
