/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */

#include "Rtf.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>


namespace rtf {

CharFormat::CharFormat()
	:
	bold(false), italic(false), underline(false), strike(false), caps(false),
	smallCaps(false), script(kBaseline), size(kDefaultSize), font(-1),
	color(-1), highlight(-1)
{
}


bool
CharFormat::operator==(const CharFormat& o) const
{
	return bold == o.bold && italic == o.italic && underline == o.underline
		&& strike == o.strike && caps == o.caps && smallCaps == o.smallCaps
		&& script == o.script && size == o.size && font == o.font
		&& color == o.color && highlight == o.highlight && link == o.link;
}


ParaFormat::ParaFormat()
	:
	align(kLeft), left(0), right(0), first(0), before(0), after(0),
	lineSpacing(0), pageBreakBefore(false)
{
}


void
AppendUtf8(std::string& out, unsigned cp)
{
	if (cp < 0x80) {
		out += (char)cp;
	} else if (cp < 0x800) {
		out += (char)(0xC0 | (cp >> 6));
		out += (char)(0x80 | (cp & 0x3F));
	} else if (cp < 0x10000) {
		out += (char)(0xE0 | (cp >> 12));
		out += (char)(0x80 | ((cp >> 6) & 0x3F));
		out += (char)(0x80 | (cp & 0x3F));
	} else {
		out += (char)(0xF0 | (cp >> 18));
		out += (char)(0x80 | ((cp >> 12) & 0x3F));
		out += (char)(0x80 | ((cp >> 6) & 0x3F));
		out += (char)(0x80 | (cp & 0x3F));
	}
}


namespace {

enum Destination {
	kNormal,
	kSkip,
	kFontTable,
	kColorTable,
	kPictureData,
	kFieldInstruction
};


struct State {
	State()
		:
		fontNumber(-1), colorIndex(0), highlightIndex(0), hidden(false),
		inTable(false), uc(1), destination(kNormal), starred(false)
	{
	}

	CharFormat	format;		// font, color and highlight are filled in later
	ParaFormat	paragraph;
	int			fontNumber;	// \fN, -1 = default
	int			colorIndex;
	int			highlightIndex;
	bool		hidden;
	bool		inTable;
	int			uc;
	Destination	destination;
	bool		starred;	// just after \*
};


// Windows-1252 0x80..0x9F; 0 = unassigned (use the byte value).
const unsigned kCp1252[32] = {
	0x20AC, 0, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
	0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017D, 0,
	0, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
	0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0, 0x017E, 0x0178
};


bool
IsOneOf(const std::string& word, const char* const* names)
{
	for (int i = 0; names[i] != NULL; i++) {
		if (word == names[i])
			return true;
	}
	return false;
}


// Groups that are written back as they are.
bool
IsPreserved(const std::string& w)
{
	static const char* const kNames[] = {
		"info", "header", "headerl", "headerr", "headerf", "footer",
		"footerl", "footerr", "footerf", NULL
	};
	return IsOneOf(w, kNames);
}


bool
IsSkippedDestination(const std::string& w)
{
	static const char* const kNames[] = {
		"stylesheet", "generator", "listtable", "listoverridetable",
		"rsidtbl", "themedata", "colorschememapping", "latentstyles",
		"datastore", "xmlnstbl", "objdata", "private", "revtbl", "filetbl",
		"template", "operator", "title", "author", "company", "comment",
		"footnote", "annotation", "nonshppict", "bkmkstart", "bkmkend", NULL
	};
	return IsOneOf(w, kNames);
}


int
HexValue(char c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}


// The position after the brace that closes the group starting at `open`.
size_t
GroupEnd(const std::string& s, size_t open)
{
	int depth = 0;
	for (size_t i = open; i < s.size(); i++) {
		if (s[i] == '\\') {
			i++;
		} else if (s[i] == '{') {
			depth++;
		} else if (s[i] == '}') {
			if (--depth == 0)
				return i + 1;
		}
	}
	return s.size();
}


class Parser {
public:
	Parser(const std::string& source)
		:
		fSource(source),
		fStack(1),
		fGroupStart(false),
		fPendingHigh(0),
		fSkipChars(0),
		fRed(-1), fGreen(-1), fBlue(-1),
		fDefaultFontNumber(-1),
		fFontNumber(-1),
		fPictureDepth(0),
		fPictureStart(0),
		fHighNibble(-1),
		fScaleX(100), fScaleY(100), fPixelWidth(0), fPixelHeight(0),
		fFieldDepth(0),
		fPageBreak(false),
		fBorderSide(0),
		fRowLeft(0)
	{
	}

	Document Process();

private:
	void _OpenGroup(size_t at);
	void _CloseGroup(size_t at);
	void _Control(size_t& i);
	void _Symbol(size_t& i);
	void _Word(const std::string& word, bool hasParam, int param,
		size_t& i);
	bool _TableWord(const std::string& word, int param);
	bool _ParagraphWord(const std::string& word, bool hasParam, int param);
	bool _CharacterWord(const std::string& word, bool hasParam, int param);
	void _PictureWord(const std::string& word, int param, size_t& i);
	void _Text(char c);
	void _Emit(const std::string& text);
	void _EmitChar(unsigned cp);
	void _AddSpan(const Span& span);
	CharFormat _CurrentFormat() const;
	int _ColorAt(int index) const;
	int _FontIndex(int number) const;
	void _EndParagraph();
	void _EndCell();
	void _EndRow();
	void _FinishPicture(size_t end);
	std::string _LinkTarget() const;

	const std::string&	fSource;
	std::vector<State>	fStack;
	std::vector<size_t>	fGroupStarts;
	bool				fGroupStart;
	unsigned			fPendingHigh;
	int					fSkipChars;

	int					fRed, fGreen, fBlue;
	int					fDefaultFontNumber;
	int					fFontNumber;		// entry being read
	std::string			fFontName;
	std::map<int, int>	fFontNumbers;		// \fN -> index

	size_t				fPictureDepth;
	size_t				fPictureStart;
	Picture				fPicture;
	int					fHighNibble;
	int					fScaleX, fScaleY, fPixelWidth, fPixelHeight;

	size_t				fFieldDepth;
	std::string			fInstruction;

	std::vector<Span>	fSpans;				// of the open paragraph
	bool				fPageBreak;

	std::vector<Cell>	fCellDefinitions;
	Cell				fNextDefinition;
	int					fBorderSide;
	int					fRowLeft;
	Cell				fCell;				// being filled
	std::vector<Cell>	fCells;				// of the open row

	Document			fDocument;
};


Document
Parser::Process()
{
	const std::string& s = fSource;
	size_t i = 0;

	while (i < s.size()) {
		char c = s[i];

		if (c == '{') {
			_OpenGroup(i);
			i++;
		} else if (c == '}') {
			_CloseGroup(i);
			i++;
		} else if (c == '\r' || c == '\n') {
			i++;
		} else if (c == '\\') {
			i++;
			if (i < s.size())
				_Control(i);
		} else {
			fGroupStart = false;
			_Text(c);
			i++;
		}
	}

	if (!fSpans.empty())
		_EndParagraph();
	if (!fCell.paragraphs.empty())
		_EndCell();
	if (!fCells.empty())
		_EndRow();

	if (fDefaultFontNumber >= 0)
		fDocument.defaultFont = _FontIndex(fDefaultFontNumber);
	return fDocument;
}


void
Parser::_OpenGroup(size_t at)
{
	fStack.push_back(fStack.back());
	fStack.back().starred = false;
	fGroupStarts.push_back(at);
	fGroupStart = true;
}


void
Parser::_CloseGroup(size_t at)
{
	fGroupStart = false;
	if (fStack.size() <= 1)
		return;

	if (fPictureDepth == fStack.size()) {
		_FinishPicture(at + 1);
		fPictureDepth = 0;
	}
	if (fFieldDepth == fStack.size())
		fFieldDepth = 0;

	fStack.pop_back();
	fGroupStarts.pop_back();
}


void
Parser::_Text(char c)
{
	State& state = fStack.back();
	switch (state.destination) {
		case kColorTable:
			if (c == ';') {
				bool any = fRed >= 0 || fGreen >= 0 || fBlue >= 0;
				fDocument.colors.push_back(any
					? (((fRed < 0 ? 0 : fRed) << 16)
						| ((fGreen < 0 ? 0 : fGreen) << 8)
						| (fBlue < 0 ? 0 : fBlue))
					: -1);
				fRed = fGreen = fBlue = -1;
			}
			break;

		case kFontTable:
			if (c != ';') {
				fFontName += c;
			} else if (fFontNumber >= 0) {
				int index = _FontIndex(fFontNumber);
				if (index >= 0)
					fDocument.fonts[index].name = fFontName;
				fFontName.clear();
			}
			break;

		case kPictureData:
		{
			int value = HexValue(c);
			if (value < 0)
				break;
			if (fHighNibble < 0) {
				fHighNibble = value;
			} else {
				fPicture.data += (char)(fHighNibble * 16 + value);
				fHighNibble = -1;
			}
			break;
		}

		case kFieldInstruction:
			fInstruction += c;
			break;

		case kNormal:
			if (fSkipChars > 0)
				fSkipChars--;
			else
				_Emit(std::string(1, c));
			break;

		default:
			break;
	}
}


// `i` is just after the backslash.
void
Parser::_Control(size_t& i)
{
	const std::string& s = fSource;
	size_t n = s.size();

	if (!isalpha((unsigned char)s[i])) {
		_Symbol(i);
		return;
	}

	size_t j = i;
	while (j < n && isalpha((unsigned char)s[j]))
		j++;
	std::string word = s.substr(i, j - i);

	bool hasParam = false;
	int param = 0;
	size_t k = j;
	bool negative = false;
	if (k < n && s[k] == '-') {
		negative = true;
		k++;
	}
	size_t digits = k;
	while (k < n && isdigit((unsigned char)s[k]))
		k++;
	if (k > digits) {
		hasParam = true;
		param = atoi(s.substr(digits, k - digits).c_str());
		if (negative)
			param = -param;
		j = k;
	}
	if (j < n && s[j] == ' ')
		j++;	// the single space delimiter belongs to the control word
	i = j;

	_Word(word, hasParam, param, i);
}


void
Parser::_Symbol(size_t& i)
{
	const std::string& s = fSource;
	char d = s[i];
	fGroupStart = false;
	i++;

	State& state = fStack.back();
	switch (d) {
		case '*':
			state.starred = true;
			break;
		case '\\':
		case '{':
		case '}':
			if (state.destination == kFieldInstruction)
				fInstruction += d;
			else
				_Emit(std::string(1, d));
			break;
		case '\'':
		{
			if (i + 1 >= s.size())
				break;
			int high = HexValue(s[i]);
			int low = HexValue(s[i + 1]);
			if (high < 0 || low < 0)
				break;
			unsigned v = (unsigned)(high * 16 + low);
			if (v >= 0x80 && v <= 0x9F && kCp1252[v - 0x80] != 0)
				v = kCp1252[v - 0x80];
			_EmitChar(v);
			i += 2;
			break;
		}
		case '~':
			_EmitChar(0xA0);
			break;
		case '_':
			_Emit("-");
			break;
		case '\n':
		case '\r':
			if (state.destination == kNormal)
				_EndParagraph();
			break;
		default:
			break;
	}
}


void
Parser::_Word(const std::string& word, bool hasParam, int param, size_t& i)
{
	State& state = fStack.back();
	bool groupStart = fGroupStart;
	fGroupStart = false;
	bool starred = state.starred;
	state.starred = false;

	if (word == "bin") {
		size_t count = param > 0 ? (size_t)param : 0;
		if (count > fSource.size() - i)
			count = fSource.size() - i;
		if (state.destination == kPictureData)
			fPicture.data.append(fSource, i, count);
		i += count;
		return;
	}
	if (state.destination == kSkip)
		return;

	if (starred) {
		// An optional destination: read the ones that matter here.
		if (word == "fldinst") {
			state.destination = kFieldInstruction;
			fInstruction.clear();
		} else if (word != "shppict")
			state.destination = kSkip;
		return;
	}

	if (groupStart) {
		if (IsPreserved(word) && !fGroupStarts.empty()) {
			size_t open = fGroupStarts.back();
			size_t end = GroupEnd(fSource, open);
			fDocument.extras.push_back(fSource.substr(open, end - open));
			i = end - 1;	// leave the closing brace to Process()
			if (i < open)
				i = open;
			state.destination = kSkip;
			return;
		}
		if (IsSkippedDestination(word)) {
			state.destination = kSkip;
			return;
		}
		if (word == "fonttbl") {
			state.destination = kFontTable;
			return;
		}
		if (word == "colortbl") {
			state.destination = kColorTable;
			fRed = fGreen = fBlue = -1;
			return;
		}
		if (word == "pict" && state.destination == kNormal) {
			state.destination = kPictureData;
			fPictureDepth = fStack.size();
			fPictureStart = fGroupStarts.back();
			fPicture = Picture();
			fHighNibble = -1;
			fScaleX = fScaleY = 100;
			fPixelWidth = fPixelHeight = 0;
			return;
		}
		if (word == "field") {
			fFieldDepth = fStack.size();
			fInstruction.clear();
			return;
		}
		if (word == "fldrslt") {
			state.format.link = _LinkTarget();
			return;
		}
	}

	switch (state.destination) {
		case kFontTable:
			if (word == "f") {
				fFontNumber = param;
				fFontName.clear();
				if (fFontNumbers.find(param) == fFontNumbers.end()) {
					fFontNumbers[param] = (int)fDocument.fonts.size();
					fDocument.fonts.push_back(Font());
				}
			} else if (fFontNumber >= 0) {
				int index = _FontIndex(fFontNumber);
				if (index < 0)
					break;
				if (word == "froman")
					fDocument.fonts[index].family = kRoman;
				else if (word == "fswiss")
					fDocument.fonts[index].family = kSwiss;
				else if (word == "fmodern")
					fDocument.fonts[index].family = kModern;
			}
			return;

		case kColorTable:
			if (word == "red")
				fRed = param & 255;
			else if (word == "green")
				fGreen = param & 255;
			else if (word == "blue")
				fBlue = param & 255;
			return;

		case kPictureData:
			_PictureWord(word, param, i);
			return;

		case kFieldInstruction:
			return;

		default:
			break;
	}

	if (word == "par" || word == "sect") {
		if (word == "par" || !fSpans.empty())
			_EndParagraph();
	} else if (word == "page") {
		if (!fSpans.empty())
			_EndParagraph();
		fPageBreak = true;
	} else if (word == "line") {
		_Emit("\n");
	} else if (word == "tab" || word == "nestcell") {
		_Emit("\t");
	} else if (word == "nestrow") {
		_Emit("\n");
	} else if (word == "uc") {
		state.uc = hasParam ? param : 1;
	} else if (word == "u" && hasParam) {
		unsigned v = (unsigned)(param < 0 ? param + 65536 : param) & 0xFFFF;
		fSkipChars = 0;
		if (v >= 0xD800 && v <= 0xDBFF) {
			fPendingHigh = v;
		} else if (v >= 0xDC00 && v <= 0xDFFF && fPendingHigh != 0) {
			_EmitChar(0x10000 + ((fPendingHigh - 0xD800) << 10)
				+ (v - 0xDC00));
			fPendingHigh = 0;
		} else
			_EmitChar(v);
		fSkipChars = state.uc;
	} else if (word == "emdash") {
		_EmitChar(0x2014);
	} else if (word == "endash") {
		_EmitChar(0x2013);
	} else if (word == "lquote") {
		_EmitChar(0x2018);
	} else if (word == "rquote") {
		_EmitChar(0x2019);
	} else if (word == "ldblquote") {
		_EmitChar(0x201C);
	} else if (word == "rdblquote") {
		_EmitChar(0x201D);
	} else if (word == "bullet") {
		_EmitChar(0x2022);
	} else if (word == "emspace") {
		_EmitChar(0x2003);
	} else if (word == "enspace") {
		_EmitChar(0x2002);
	} else if (word == "deff") {
		fDefaultFontNumber = param;
	} else if (word == "paperw") {
		fDocument.page.width = param;
	} else if (word == "paperh") {
		fDocument.page.height = param;
	} else if (word == "margl") {
		fDocument.page.left = param;
	} else if (word == "margr") {
		fDocument.page.right = param;
	} else if (word == "margt") {
		fDocument.page.top = param;
	} else if (word == "margb") {
		fDocument.page.bottom = param;
	} else if (!_TableWord(word, param)
		&& !_ParagraphWord(word, hasParam, param)) {
		_CharacterWord(word, hasParam, param);
	}
}


bool
Parser::_TableWord(const std::string& word, int param)
{
	if (word == "trowd") {
		fCellDefinitions.clear();
		fNextDefinition = Cell();
		fBorderSide = 0;
		fRowLeft = 0;
	} else if (word == "trleft") {
		fRowLeft = param;
	} else if (word == "clbrdrt") {
		fBorderSide = kTop;
		fNextDefinition.borders |= kTop;
	} else if (word == "clbrdrl") {
		fBorderSide = kLeftSide;
		fNextDefinition.borders |= kLeftSide;
	} else if (word == "clbrdrb") {
		fBorderSide = kBottom;
		fNextDefinition.borders |= kBottom;
	} else if (word == "clbrdrr") {
		fBorderSide = kRightSide;
		fNextDefinition.borders |= kRightSide;
	} else if (word == "brdrnone" || word == "brdrnil") {
		fNextDefinition.borders &= ~fBorderSide;
	} else if (word == "clcbpat") {
		fNextDefinition.shading = _ColorAt(param);
	} else if (word == "cellx") {
		fNextDefinition.right = param;
		fCellDefinitions.push_back(fNextDefinition);
		fNextDefinition = Cell();
		fBorderSide = 0;
	} else if (word == "cell") {
		_EndParagraph();
		_EndCell();
	} else if (word == "row") {
		_EndRow();
	} else if (word == "intbl") {
		fStack.back().inTable = true;
	} else
		return false;
	return true;
}


bool
Parser::_ParagraphWord(const std::string& word, bool hasParam, int param)
{
	State& state = fStack.back();
	ParaFormat& format = state.paragraph;

	if (word == "pard") {
		format = ParaFormat();
		state.inTable = false;
	} else if (word == "ql") {
		format.align = kLeft;
	} else if (word == "qc") {
		format.align = kCenter;
	} else if (word == "qr") {
		format.align = kRight;
	} else if (word == "qj") {
		format.align = kJustify;
	} else if (word == "li" || word == "lin") {
		format.left = param;
	} else if (word == "ri" || word == "rin") {
		format.right = param;
	} else if (word == "fi") {
		format.first = param;
	} else if (word == "sb") {
		format.before = param;
	} else if (word == "sa") {
		format.after = param;
	} else if (word == "sl") {
		format.lineSpacing = param > 0 ? param : 0;
	} else if (word == "tx" && hasParam) {
		format.tabs.push_back(param);
	} else if (word == "pagebb") {
		format.pageBreakBefore = true;
	} else
		return false;
	return true;
}


bool
Parser::_CharacterWord(const std::string& word, bool hasParam, int param)
{
	State& state = fStack.back();
	CharFormat& format = state.format;
	bool on = !hasParam || param != 0;

	if (word == "b") {
		format.bold = on;
	} else if (word == "i") {
		format.italic = on;
	} else if (word == "ul" || word == "uld" || word == "uldb"
		|| word == "ulw" || word == "ulwave") {
		format.underline = on;
	} else if (word == "ulnone") {
		format.underline = false;
	} else if (word == "strike" || word == "striked") {
		format.strike = on;
	} else if (word == "caps") {
		format.caps = on;
	} else if (word == "scaps") {
		format.smallCaps = on;
	} else if (word == "super") {
		format.script = on ? kSuperscript : kBaseline;
	} else if (word == "sub") {
		format.script = on ? kSubscript : kBaseline;
	} else if (word == "nosupersub") {
		format.script = kBaseline;
	} else if (word == "v") {
		state.hidden = on;
	} else if (word == "plain") {
		std::string link = format.link;
		format = CharFormat();
		format.link = link;
		state.fontNumber = -1;
		state.colorIndex = 0;
		state.highlightIndex = 0;
		state.hidden = false;
	} else if (word == "f") {
		state.fontNumber = param;
	} else if (word == "fs") {
		format.size = hasParam && param > 0 ? param : kDefaultSize;
	} else if (word == "cf") {
		state.colorIndex = hasParam ? param : 0;
	} else if (word == "highlight" || word == "cb" || word == "chcbpat") {
		state.highlightIndex = hasParam ? param : 0;
	} else
		return false;
	return true;
}


void
Parser::_PictureWord(const std::string& word, int param, size_t&)
{
	if (word == "pngblip")
		fPicture.mime = "image/png";
	else if (word == "jpegblip")
		fPicture.mime = "image/jpeg";
	else if (word == "picwgoal")
		fPicture.width = param;
	else if (word == "pichgoal")
		fPicture.height = param;
	else if (word == "picw")
		fPixelWidth = param;
	else if (word == "pich")
		fPixelHeight = param;
	else if (word == "picscalex")
		fScaleX = param;
	else if (word == "picscaley")
		fScaleY = param;
}


void
Parser::_FinishPicture(size_t end)
{
	if (fPicture.width <= 0)
		fPicture.width = fPixelWidth * 15;
	if (fPicture.height <= 0)
		fPicture.height = fPixelHeight * 15;
	if (fScaleX > 0)
		fPicture.width = (int)((long)fPicture.width * fScaleX / 100);
	if (fScaleY > 0)
		fPicture.height = (int)((long)fPicture.height * fScaleY / 100);

	if (fPicture.mime.empty() || fPicture.data.empty()) {
		// A kind that cannot be shown: keep it as it was.
		fPicture.mime.clear();
		fPicture.data = fSource.substr(fPictureStart, end - fPictureStart);
	}

	// The enclosing group decides the format.
	Span span;
	span.format = _CurrentFormat();
	span.picture = (int)fDocument.pictures.size();
	fDocument.pictures.push_back(fPicture);
	fSpans.push_back(span);
	fPicture = Picture();
}


// The address of a HYPERLINK field instruction, or empty.
std::string
Parser::_LinkTarget() const
{
	size_t at = fInstruction.find("HYPERLINK");
	if (at == std::string::npos)
		return std::string();
	size_t open = fInstruction.find('"', at);
	if (open == std::string::npos)
		return std::string();
	size_t close = fInstruction.find('"', open + 1);
	if (close == std::string::npos)
		return std::string();
	std::string target = fInstruction.substr(open + 1, close - open - 1);
	// \l "name" links to a bookmark in the same document.
	if (fInstruction.substr(at, open - at).find('l', 9) != std::string::npos)
		target = "#" + target;
	return target;
}


int
Parser::_ColorAt(int index) const
{
	if (index < 0 || (size_t)index >= fDocument.colors.size())
		return -1;
	return fDocument.colors[index];
}


int
Parser::_FontIndex(int number) const
{
	std::map<int, int>::const_iterator found = fFontNumbers.find(number);
	return found == fFontNumbers.end() ? -1 : found->second;
}


CharFormat
Parser::_CurrentFormat() const
{
	const State& state = fStack.back();
	CharFormat format = state.format;
	int number = state.fontNumber >= 0 ? state.fontNumber
		: fDefaultFontNumber;
	format.font = _FontIndex(number);
	// Entry 0 of the color table is the (empty) "auto" color.
	format.color = state.colorIndex > 0 ? _ColorAt(state.colorIndex) : -1;
	format.highlight = state.highlightIndex > 0
		? _ColorAt(state.highlightIndex) : -1;
	return format;
}


void
Parser::_EmitChar(unsigned cp)
{
	std::string out;
	AppendUtf8(out, cp);
	_Emit(out);
}


// Appends text in the current state. Fallback characters that follow a \u
// escape are dropped here.
void
Parser::_Emit(const std::string& text)
{
	const State& state = fStack.back();
	if (state.destination != kNormal || text.empty())
		return;
	if (fSkipChars > 0) {
		fSkipChars--;
		return;
	}
	if (state.hidden)
		return;

	Span span;
	span.format = _CurrentFormat();
	span.text = text;
	_AddSpan(span);
}


void
Parser::_AddSpan(const Span& span)
{
	if (!fSpans.empty() && fSpans.back().picture < 0
		&& fSpans.back().format == span.format) {
		fSpans.back().text += span.text;
	} else
		fSpans.push_back(span);
}


void
Parser::_EndParagraph()
{
	const State& state = fStack.back();
	if (state.destination != kNormal)
		return;

	Paragraph paragraph;
	paragraph.format = state.paragraph;
	CharFormat current = _CurrentFormat();
	paragraph.mark.font = current.font;
	paragraph.mark.size = current.size;
	paragraph.spans.swap(fSpans);
	if (fPageBreak) {
		paragraph.format.pageBreakBefore = true;
		fPageBreak = false;
	}

	if (state.inTable) {
		fCell.paragraphs.push_back(paragraph);
		return;
	}
	Block block;
	block.paragraph = paragraph;
	fDocument.blocks.push_back(block);
}


void
Parser::_EndCell()
{
	// \cell without \intbl: the text went into the document; take it back.
	if (fCell.paragraphs.empty() && !fDocument.blocks.empty()
		&& !fDocument.blocks.back().IsTable()) {
		fCell.paragraphs.push_back(fDocument.blocks.back().paragraph);
		fDocument.blocks.pop_back();
	}
	fCells.push_back(fCell);
	fCell = Cell();
}


void
Parser::_EndRow()
{
	if (fCells.empty())
		return;

	Row row;
	row.left = fRowLeft;
	row.cells.swap(fCells);
	int edge = fRowLeft;
	for (size_t i = 0; i < row.cells.size(); i++) {
		Cell& cell = row.cells[i];
		if (i < fCellDefinitions.size()) {
			cell.right = fCellDefinitions[i].right;
			cell.borders = fCellDefinitions[i].borders;
			cell.shading = fCellDefinitions[i].shading;
		} else
			cell.right = edge + 1440;
		edge = cell.right;
	}

	if (fDocument.blocks.empty() || !fDocument.blocks.back().IsTable())
		fDocument.blocks.push_back(Block());
	fDocument.blocks.back().rows.push_back(row);
}


// #pragma mark - writing


std::string
Num(long v)
{
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%ld", v);
	return buffer;
}


void
AppendEscaped(std::string& out, const std::string& t)
{
	size_t end = t.size();
	size_t i = 0;
	while (i < end) {
		unsigned char c = (unsigned char)t[i];
		if (c == '\n') {
			out += "\\line ";
			i++;
		} else if (c == '\t') {
			out += "\\tab ";
			i++;
		} else if (c == '\\' || c == '{' || c == '}') {
			out += '\\';
			out += (char)c;
			i++;
		} else if (c < 32) {
			i++;
		} else if (c < 128) {
			out += (char)c;
			i++;
		} else {
			unsigned cp = 0;
			size_t len = 0;
			if ((c & 0xE0) == 0xC0) {
				len = 2;
				cp = c & 0x1F;
			} else if ((c & 0xF0) == 0xE0) {
				len = 3;
				cp = c & 0x0F;
			} else if ((c & 0xF8) == 0xF0) {
				len = 4;
				cp = c & 0x07;
			}

			bool valid = len > 0 && i + len <= end;
			for (size_t k = 1; valid && k < len; k++) {
				unsigned char cc = (unsigned char)t[i + k];
				if ((cc & 0xC0) != 0x80)
					valid = false;
				else
					cp = (cp << 6) | (cc & 0x3F);
			}

			if (!valid) {
				out += '?';
				i++;
				continue;
			}
			i += len;

			if (cp == 0xA0) {
				out += "\\~";
			} else if (cp > 0xFFFF) {
				cp -= 0x10000;
				unsigned high = 0xD800 + (cp >> 10);
				unsigned low = 0xDC00 + (cp & 0x3FF);
				out += "\\u" + Num((long)high - 65536) + "?\\u"
					+ Num((long)low - 65536) + "?";
			} else {
				out += "\\u" + Num(cp > 32767 ? (long)cp - 65536 : (long)cp)
					+ "?";
			}
		}
	}
}


class Writer {
public:
	Writer(const Document& document)
		:
		fDocument(document),
		fColors(document.colors)
	{
		if (fColors.empty())
			fColors.push_back(-1);
	}

	std::string Run();

private:
	int _Color(int color);
	std::string _Controls(const CharFormat& format);
	void _Paragraph(std::string& out, const Paragraph& paragraph,
		bool inTable);
	void _Spans(std::string& out, const std::vector<Span>& spans);
	void _Picture(std::string& out, const Picture& picture);
	void _Row(std::string& out, const Row& row);

	const Document&		fDocument;
	std::vector<int>	fColors;
};


int
Writer::_Color(int color)
{
	for (size_t i = 1; i < fColors.size(); i++) {
		if (fColors[i] == color)
			return (int)i;
	}
	fColors.push_back(color);
	return (int)fColors.size() - 1;
}


std::string
Writer::_Controls(const CharFormat& f)
{
	std::string out = "\\plain";
	int font = f.font >= 0 ? f.font : fDocument.defaultFont;
	out += "\\f" + Num(font >= 0 ? font : 0);
	out += "\\fs" + Num(f.size);
	if (f.bold)
		out += "\\b";
	if (f.italic)
		out += "\\i";
	if (f.underline)
		out += "\\ul";
	if (f.strike)
		out += "\\strike";
	if (f.caps)
		out += "\\caps";
	if (f.smallCaps)
		out += "\\scaps";
	if (f.script == kSuperscript)
		out += "\\super";
	else if (f.script == kSubscript)
		out += "\\sub";
	if (f.color >= 0)
		out += "\\cf" + Num(_Color(f.color));
	if (f.highlight >= 0) {
		int index = _Color(f.highlight);
		out += "\\highlight" + Num(index) + "\\chcbpat" + Num(index);
	}
	return out;
}


void
Writer::_Picture(std::string& out, const Picture& picture)
{
	if (picture.mime.empty()) {
		out += picture.data;
		return;
	}
	out += "{\\pict";
	out += picture.mime == "image/jpeg" ? "\\jpegblip" : "\\pngblip";
	out += "\\picw" + Num(picture.width / 15) + "\\pich"
		+ Num(picture.height / 15) + "\\picwgoal" + Num(picture.width)
		+ "\\pichgoal" + Num(picture.height) + "\n";
	static const char* const kHex = "0123456789abcdef";
	for (size_t i = 0; i < picture.data.size(); i++) {
		unsigned char c = (unsigned char)picture.data[i];
		out += kHex[c >> 4];
		out += kHex[c & 15];
		if (i % 64 == 63)
			out += '\n';
	}
	out += "}";
}


void
Writer::_Spans(std::string& out, const std::vector<Span>& spans)
{
	size_t i = 0;
	while (i < spans.size()) {
		const std::string& link = spans[i].format.link;
		size_t end = i + 1;
		if (!link.empty()) {
			while (end < spans.size() && spans[end].format.link == link)
				end++;
			bool bookmark = link[0] == '#';
			out += "{\\field{\\*\\fldinst HYPERLINK ";
			if (bookmark)
				out += "\\\\l ";
			out += "\"";
			AppendEscaped(out, bookmark ? link.substr(1) : link);
			out += "\"}{\\fldrslt ";
		}
		for (; i < end; i++) {
			const Span& span = spans[i];
			out += "{" + _Controls(span.format);
			if (span.picture >= 0
				&& (size_t)span.picture < fDocument.pictures.size()) {
				_Picture(out, fDocument.pictures[span.picture]);
			} else {
				out += ' ';
				AppendEscaped(out, span.text);
			}
			out += "}";
		}
		if (!link.empty())
			out += "}}";
	}
}


// Without the \par or \cell that ends it.
void
Writer::_Paragraph(std::string& out, const Paragraph& paragraph, bool inTable)
{
	const ParaFormat& f = paragraph.format;
	out += "\\pard";
	if (inTable)
		out += "\\intbl";
	out += "\\plain";
	if (f.align == kCenter)
		out += "\\qc";
	else if (f.align == kRight)
		out += "\\qr";
	else if (f.align == kJustify)
		out += "\\qj";
	if (f.pageBreakBefore)
		out += "\\pagebb";
	if (f.first != 0)
		out += "\\fi" + Num(f.first);
	if (f.left != 0)
		out += "\\li" + Num(f.left);
	if (f.right != 0)
		out += "\\ri" + Num(f.right);
	if (f.before != 0)
		out += "\\sb" + Num(f.before);
	if (f.after != 0)
		out += "\\sa" + Num(f.after);
	if (f.lineSpacing != 0)
		out += "\\sl" + Num(f.lineSpacing) + "\\slmult1";
	for (size_t i = 0; i < f.tabs.size(); i++)
		out += "\\tx" + Num(f.tabs[i]);
	out += ' ';
	_Spans(out, paragraph.spans);
	out += _Controls(paragraph.mark);
}


void
Writer::_Row(std::string& out, const Row& row)
{
	out += "\\trowd\\trgaph40";
	if (row.left != 0)
		out += "\\trleft" + Num(row.left);
	for (size_t i = 0; i < row.cells.size(); i++) {
		const Cell& cell = row.cells[i];
		static const struct { int side; const char* word; } kSides[] = {
			{kTop, "\\clbrdrt"}, {kLeftSide, "\\clbrdrl"},
			{kBottom, "\\clbrdrb"}, {kRightSide, "\\clbrdrr"}
		};
		for (int s = 0; s < 4; s++) {
			if ((cell.borders & kSides[s].side) != 0)
				out += std::string(kSides[s].word) + "\\brdrs\\brdrw10";
		}
		if (cell.shading >= 0)
			out += "\\clcbpat" + Num(_Color(cell.shading));
		out += "\\cellx" + Num(cell.right);
	}
	out += "\n";
	for (size_t i = 0; i < row.cells.size(); i++) {
		const Cell& cell = row.cells[i];
		if (cell.paragraphs.empty())
			out += "\\pard\\intbl ";
		for (size_t k = 0; k < cell.paragraphs.size(); k++) {
			if (k > 0)
				out += "\\par\n";
			_Paragraph(out, cell.paragraphs[k], true);
		}
		out += "\\cell\n";
	}
	out += "\\row\n";
}


std::string
Writer::Run()
{
	// The body first: it can add colors to the table.
	std::string body;
	for (size_t i = 0; i < fDocument.blocks.size(); i++) {
		const Block& block = fDocument.blocks[i];
		if (block.IsTable()) {
			for (size_t r = 0; r < block.rows.size(); r++)
				_Row(body, block.rows[r]);
		} else {
			_Paragraph(body, block.paragraph, false);
			body += "\\par\n";
		}
	}

	std::string out = "{\\rtf1\\ansi\\ansicpg1252\\deff"
		+ Num(fDocument.defaultFont >= 0 ? fDocument.defaultFont : 0)
		+ "\\uc1\n{\\fonttbl";
	if (fDocument.fonts.empty())
		out += "{\\f0\\fnil Arial;}";
	for (size_t i = 0; i < fDocument.fonts.size(); i++) {
		const Font& font = fDocument.fonts[i];
		const char* family = font.family == kRoman ? "\\froman"
			: font.family == kSwiss ? "\\fswiss"
			: font.family == kModern ? "\\fmodern" : "\\fnil";
		out += "{\\f" + Num((long)i) + family + " ";
		AppendEscaped(out, font.name);
		out += ";}";
	}
	out += "}\n";

	if (fColors.size() > 1) {
		out += "{\\colortbl ";
		for (size_t i = 0; i < fColors.size(); i++) {
			if (fColors[i] >= 0) {
				out += "\\red" + Num((fColors[i] >> 16) & 255) + "\\green"
					+ Num((fColors[i] >> 8) & 255) + "\\blue"
					+ Num(fColors[i] & 255);
			}
			out += ";";
		}
		out += "}\n";
	}

	const Page& page = fDocument.page;
	out += "\\paperw" + Num(page.width) + "\\paperh" + Num(page.height)
		+ "\\margl" + Num(page.left) + "\\margr" + Num(page.right)
		+ "\\margt" + Num(page.top) + "\\margb" + Num(page.bottom) + "\n";
	for (size_t i = 0; i < fDocument.extras.size(); i++)
		out += fDocument.extras[i] + "\n";

	out += body;
	out += "}\n";
	return out;
}


void
AppendPlainText(std::string& out, const Paragraph& paragraph)
{
	for (size_t i = 0; i < paragraph.spans.size(); i++)
		out += paragraph.spans[i].text;
}

}	// namespace


Document
Parse(const std::string& source)
{
	Parser parser(source);
	return parser.Process();
}


std::string
Write(const Document& document)
{
	Writer writer(document);
	return writer.Run();
}


std::string
PlainText(const Document& document)
{
	std::string out;
	for (size_t i = 0; i < document.blocks.size(); i++) {
		const Block& block = document.blocks[i];
		if (!block.IsTable()) {
			AppendPlainText(out, block.paragraph);
			out += '\n';
			continue;
		}
		for (size_t r = 0; r < block.rows.size(); r++) {
			const Row& row = block.rows[r];
			for (size_t c = 0; c < row.cells.size(); c++) {
				if (c > 0)
					out += '\t';
				const std::vector<Paragraph>& paragraphs
					= row.cells[c].paragraphs;
				for (size_t k = 0; k < paragraphs.size(); k++) {
					if (k > 0)
						out += ' ';
					AppendPlainText(out, paragraphs[k]);
				}
			}
			out += '\n';
		}
	}
	return out;
}

}	// namespace rtf
