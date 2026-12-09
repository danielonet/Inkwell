/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "RichTextView.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include <set>
#include <vector>

#include <Application.h>
#include <Catalog.h>
#include <Clipboard.h>
#include <Font.h>
#include <Layout.h>
#include <MenuItem.h>
#include <Message.h>
#include <MessageRunner.h>
#include <PopUpMenu.h>
#include <WebView.h>

#include "EditorView.h"
#include "FormatBar.h"
#include "MarkdownView.h"
#include "RtfHtml.h"
#include "SpellService.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "RichTextView"


static const bigtime_t kSpellDelay = 500000;	// 0.5 s after the last edit
static const size_t kMaxSpellCheckBytes = 2 * 1024 * 1024;

// Calls made before the page has loaded; made in this order.
enum {
	SLOT_COLORS,
	SLOT_CONTENT,
	SLOT_READING
};

enum {
	MSG_RICH_SPELL_CHECK	= 'rsck',
	MSG_RICH_REPLACE		= 'rsrp',
	MSG_RICH_ADD			= 'rsad'
};


static std::vector<std::string>
Arguments(const std::string& first)
{
	return std::vector<std::string>(1, first);
}


static int32
ColorValue(const rgb_color& color)
{
	return (color.red << 16) | (color.green << 8) | color.blue;
}


static std::string
Hex(const rgb_color& color)
{
	BString hex;
	hex.SetToFormat("#%02x%02x%02x", color.red, color.green, color.blue);
	return hex.String();
}


// Names of the installed font families, in lower case.
static std::set<std::string>
InstalledFonts()
{
	std::set<std::string> names;
	int32 count = count_font_families();
	for (int32 i = 0; i < count; i++) {
		font_family family;
		if (get_font_family(i, &family) != B_OK)
			continue;
		std::string name(family);
		for (size_t k = 0; k < name.size(); k++)
			name[k] = static_cast<char>(tolower(static_cast<unsigned char>(name[k])));
		names.insert(name);
	}
	return names;
}


RichTextView::RichTextView(const char* name)
	:
	WebHost(name, "editor.html"),
	fBar(new FormatBar()),
	fModified(false),
	fSavedVersion(0),
	fTextColor(0),
	fPaperColor(0xFFFFFF),
	fSpellActive(false),
	fSpellRunner(NULL),
	fReading(false)
{
	// The web view is added below the toolbar when it arrives.
	GetLayout()->AddView(fBar);
	ApplyTheme(ThemeAt(THEME_SYSTEM));
	SendReading(READING_OFF, SLOT_READING);
}


RichTextView::~RichTextView()
{
	delete fSpellRunner;
}


void
RichTextView::AttachedToWindow()
{
	WebHost::AttachedToWindow();
	fBar->SetTarget(BMessenger(this));
	// Reports that arrived while the tab was hidden are lost.
	_ScheduleSpellCheck();
}


status_t
RichTextView::Load(const std::string& data)
{
	// Anything else would be damaged by saving it as rich text.
	size_t start = data.find_first_not_of(" \t\r\n");
	if (start != std::string::npos && data.compare(start, 5, "{\\rtf") != 0)
		return B_BAD_DATA;

	fDocument = rtf::Parse(data);

	const rtf::Page& page = fDocument.page;
	BString size;
	size << page.width / 20 << ' ' << page.left / 20 << ' ' << page.right / 20
		<< ' ' << page.top / 20 << ' ' << page.bottom / 20;

	std::vector<std::string> arguments;
	std::set<std::string> fonts = InstalledFonts();
	arguments.push_back(rtf::ToHtml(fDocument, &fonts));
	arguments.push_back(size.String());
	Call("inkwellLoad", arguments, SLOT_CONTENT);

	fSavedVersion = 0;
	_SetModified(false);
	return B_OK;
}


int32
RichTextView::_Version()
{
	std::string version;
	if (CallForResult("inkwellVersion", version) != B_OK)
		return -1;
	return atol(version.c_str());
}


status_t
RichTextView::Serialize(std::string& data, int32& version)
{
	version = _Version();
	std::string html;
	status_t status = version < 0 ? B_NO_INIT
		: CallForResult("inkwellHtml", html);
	if (status != B_OK)
		return status;

	data = rtf::Write(rtf::FromHtml(html, fDocument, fTextColor, fPaperColor));
	return B_OK;
}


void
RichTextView::SetSaved(int32 version)
{
	fSavedVersion = version;
	_SetModified(false);
}


bool
RichTextView::CheckModified()
{
	if (!fModified && _Version() > fSavedVersion)
		_SetModified(true);
	return fModified;
}


void
RichTextView::_SetModified(bool modified)
{
	if (fModified == modified)
		return;
	fModified = modified;
	if (fTarget.IsValid())
		fTarget.SendMessage(MSG_MODIFIED_CHANGED);
}


void
RichTextView::SetNotifyTarget(const BMessenger& target)
{
	fTarget = target;
}


void
RichTextView::ApplyTheme(const Theme& theme)
{
	fTextColor = ColorValue(theme.text);
	fPaperColor = ColorValue(theme.background);

	// The area around the page.
	rgb_color black = {0, 0, 0, 255};
	rgb_color desk = Blend(theme.background, IsDark(theme.background)
		? black : theme.text, IsDark(theme.background) ? 0.35f : 0.14f);

	std::string colors = Hex(theme.background) + ' ' + Hex(theme.text) + ' '
		+ Hex(desk) + ' ' + Hex(theme.link) + ' ' + Hex(theme.squiggle) + ' '
		+ Hex(Blend(theme.background, theme.text, 0.22f));
	SetViewColor(desk);
	Call("inkwellColors", Arguments(colors), SLOT_COLORS);
}


void
RichTextView::SetReading(bool reading)
{
	if (reading == fReading)
		return;
	fReading = reading;
	if (reading)
		fBar->Hide();
	else
		fBar->Show();
	SendReading(reading ? READING_ON : READING_OFF, SLOT_READING);
}


void
RichTextView::_Command(const char* name, const std::string& argument)
{
	std::vector<std::string> arguments;
	arguments.push_back(name);
	arguments.push_back(argument);
	Call("inkwellCommand", arguments);
}


// The page's font list for an installed family, with a fallback of its kind.
static std::string
FontArgument(const char* family)
{
	BString name(family);
	const char* generic = "sans-serif";
	if (name.IFindFirst("mono") >= 0 || name.IFindFirst("courier") >= 0)
		generic = "monospace";
	else if ((name.IFindFirst("serif") >= 0 && name.IFindFirst("sans") < 0)
		|| name.IFindFirst("times") >= 0) {
		generic = "serif";
	}
	name.RemoveSet("'\"\\;,<>&");
	return std::string("'") + name.String() + "', " + generic;
}


void
RichTextView::Format(const char* command, const char* argument)
{
	if (strcmp(command, "save") == 0)
		fTarget.SendMessage(MSG_RICH_SAVE);
	else if (strcmp(command, "undo") == 0)
		Edit(B_UNDO);
	else if (strcmp(command, "redo") == 0)
		Edit(B_REDO);
	else if (strcmp(command, "cut") == 0)
		Edit(B_CUT);
	else if (strcmp(command, "copy") == 0)
		Edit(B_COPY);
	else if (strcmp(command, "paste") == 0)
		Edit(B_PASTE);
	else if (strcmp(command, "font") == 0)
		_Command(command, FontArgument(argument));
	else
		_Command(command, argument);
	// Keep typing in the document.
	MakeFocus(true);
}


void
RichTextView::Edit(uint32 what)
{
	switch (what) {
		case B_UNDO:
			_Command("undo");
			break;
		case B_REDO:
			_Command("redo");
			break;
		case B_SELECT_ALL:
			_Command("selectAll");
			break;
		case B_CUT:
		case B_COPY:
			if (WebView() != NULL) {
				BMessage message(what);
				BMessenger(WebView()).SendMessage(&message);
			}
			break;
		case B_PASTE:
		{
			if (!be_clipboard->Lock())
				break;
			const char* text;
			ssize_t length;
			std::string pasted;
			if (be_clipboard->Data()->FindData("text/plain", B_MIME_TYPE,
					reinterpret_cast<const void**>(&text), &length) == B_OK) {
				pasted.assign(text, static_cast<size_t>(length));
			}
			be_clipboard->Unlock();
			if (!pasted.empty())
				_Command("insert", pasted);
			break;
		}
	}
}


// "inkwell-<what>:<n>:<details>"
void
RichTextView::PageTitle(const BString& title)
{
	if (title == "inkwell-ready") {
		_ScheduleSpellCheck();
		return;
	}
	BMessage request;
	if (ReadingRequest(title, request)) {
		fTarget.SendMessage(&request);
		return;
	}
	int32 colon = title.FindFirst(':');
	if (colon < 0)
		return;
	BString what;
	title.CopyInto(what, 0, colon);
	int32 second = title.FindFirst(':', colon + 1);
	BString details;
	if (second >= 0)
		title.CopyInto(details, second + 1, title.Length() - second - 1);

	if (what == "inkwell-state") {
		fBar->SetState(details);
	} else if (what == "inkwell-changed") {
		// The report may be older than the last save.
		if (atol(details.String()) > fSavedVersion)
			_SetModified(true);
		_ScheduleSpellCheck();
	} else if (what == "inkwell-link") {
		BMessage clicked(MSG_LINK_CLICKED);
		clicked.AddString("url", details);
		fTarget.SendMessage(&clicked);
	} else if (what == "inkwell-spell")
		_ShowSuggestions(details);
}


// #pragma mark - spell checking


void
RichTextView::SetSpellChecking(bool active)
{
	fSpellActive = active;
	if (!active)
		Call("inkwellMarks", Arguments(std::string()));
	else
		_ScheduleSpellCheck();
}


void
RichTextView::_ScheduleSpellCheck()
{
	delete fSpellRunner;
	fSpellRunner = NULL;
	if (!fSpellActive || Window() == NULL)
		return;

	BMessage check(MSG_RICH_SPELL_CHECK);
	fSpellRunner = new BMessageRunner(BMessenger(this), &check, kSpellDelay, 1);
}


// Length in the page's (UTF-16) units of the first `bytes` of UTF-8 text.
static size_t
Units(const std::string& text, size_t bytes)
{
	size_t units = 0;
	for (size_t i = 0; i < bytes && i < text.size(); i++) {
		unsigned char c = static_cast<unsigned char>(text[i]);
		if ((c & 0xC0) != 0x80)
			units += c >= 0xF0 ? 2 : 1;
	}
	return units;
}


void
RichTextView::_RunSpellCheck()
{
	const spell::Dictionary* dictionary
		= SpellService::Instance().Dictionary();
	std::string text;
	if (!fSpellActive || dictionary == NULL
		|| CallForResult("inkwellTexts", text) != B_OK
		|| text.size() > kMaxSpellCheckBytes) {
		return;
	}

	BString list;
	size_t begin = 0;
	for (int32 line = 0; begin <= text.size(); line++) {
		size_t end = text.find('\n', begin);
		if (end == std::string::npos)
			end = text.size();
		std::string paragraph = text.substr(begin, end - begin);
		std::vector<spell::Range> found
			= spell::FindMisspellings(*dictionary, paragraph, false);
		for (size_t i = 0; i < found.size(); i++) {
			if (list.Length() > 0)
				list << ';';
			list << static_cast<int32>(line) << ','
				<< static_cast<int32>(Units(paragraph, found[i].begin)) << ','
				<< static_cast<int32>(Units(paragraph, found[i].end));
		}
		begin = end + 1;
	}
	Call("inkwellMarks", Arguments(list.String()));
}


// "<mark>:<x>:<y>:<word>"
void
RichTextView::_ShowSuggestions(const BString& details)
{
	const spell::Dictionary* dictionary
		= SpellService::Instance().Dictionary();
	int32 first = details.FindFirst(':');
	int32 second = details.FindFirst(':', first + 1);
	int32 third = details.FindFirst(':', second + 1);
	if (dictionary == NULL || WebView() == NULL || first < 0 || second < 0
		|| third < 0) {
		return;
	}
	int32 mark = atoi(details.String());
	BPoint where(atoi(details.String() + first + 1),
		atoi(details.String() + second + 1));
	std::string word(details.String() + third + 1);

	std::vector<std::string> suggestions = dictionary->Suggest(word);
	BPopUpMenu* menu = new BPopUpMenu("spelling", false, false);
	for (size_t i = 0; i < suggestions.size(); i++) {
		BMessage* message = new BMessage(MSG_RICH_REPLACE);
		message->AddInt32("mark", mark);
		message->AddString("replacement", suggestions[i].c_str());
		menu->AddItem(new BMenuItem(suggestions[i].c_str(), message));
	}
	if (suggestions.empty()) {
		BMenuItem* none = new BMenuItem(B_TRANSLATE("(no suggestions)"), NULL);
		none->SetEnabled(false);
		menu->AddItem(none);
	}
	menu->AddSeparatorItem();
	BMessage* add = new BMessage(MSG_RICH_ADD);
	add->AddString("word", word.c_str());
	menu->AddItem(new BMenuItem(B_TRANSLATE("Add to dictionary"), add));
	menu->SetTargetForItems(this);
	// Asynchronous: the menu deletes itself when it closes.
	menu->Go(WebView()->ConvertToScreen(where), true, true, true);
}


void
RichTextView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case MSG_FORMAT:
		{
			const char* command;
			const char* argument;
			if (message->FindString("command", &command) == B_OK
				&& message->FindString("argument", &argument) == B_OK) {
				Format(command, argument);
			}
			break;
		}

		case MSG_RICH_SPELL_CHECK:
			delete fSpellRunner;
			fSpellRunner = NULL;
			_RunSpellCheck();
			break;

		case MSG_RICH_REPLACE:
		{
			int32 mark;
			const char* replacement;
			if (message->FindInt32("mark", &mark) != B_OK
				|| message->FindString("replacement", &replacement) != B_OK) {
				break;
			}
			std::vector<std::string> arguments;
			BString index;
			index << mark;
			arguments.push_back(index.String());
			arguments.push_back(replacement);
			Call("inkwellReplace", arguments);
			break;
		}

		case MSG_RICH_ADD:
		{
			const char* word;
			if (message->FindString("word", &word) != B_OK)
				break;
			SpellService::Instance().AddPersonalWord(word);
			_RunSpellCheck();
			// Other open tabs should forget the word too.
			if (fTarget.IsValid())
				fTarget.SendMessage(MSG_SPELLING_CHANGED);
			break;
		}

		default:
			WebHost::MessageReceived(message);
			break;
	}
}
