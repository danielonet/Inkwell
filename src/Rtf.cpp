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
	bold(false),
	italic(false),
	underline(false),
	strike(false),
	caps(false),
	smallCaps(false),
	script(kBaseline),
	size(kDefaultSize),
	font(-1),
	color(-1),
	highlight(-1)
{
}


bool
CharFormat::operator==(const CharFormat& other) const
{
	return bold == other.bold && italic == other.italic && underline == other.underline
		&& strike == other.strike && caps == other.caps && smallCaps == other.smallCaps
		&& script == other.script && size == other.size && font == other.font
		&& color == other.color && highlight == other.highlight && link == other.link;
}


ParaFormat::ParaFormat()
	:
	align(kLeft),
	left(0),
	right(0),
	first(0),
	before(0),
	after(0),
	lineSpacing(0),
	pageBreakBefore(false)
{
}


void
AppendUtf8(std::string& out, unsigned codePoint)
{
	if (codePoint < 0x80) {
		out += static_cast<char>(codePoint);
	} else if (codePoint < 0x800) {
		out += static_cast<char>(0xC0 | (codePoint >> 6));
		out += static_cast<char>(0x80 | (codePoint & 0x3F));
	} else if (codePoint < 0x10000) {
		out += static_cast<char>(0xE0 | (codePoint >> 12));
		out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
		out += static_cast<char>(0x80 | (codePoint & 0x3F));
	} else {
		out += static_cast<char>(0xF0 | (codePoint >> 18));
		out += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F));
		out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
		out += static_cast<char>(0x80 | (codePoint & 0x3F));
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
		fontNumber(-1),
		colorIndex(0),
		highlightIndex(0),
		hidden(false),
		inTable(false),
		uc(1),
		destination(kNormal),
		starred(false)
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
IsPreserved(const std::string& word)
{
	static const char* const kNames[] = {
		"info", "header", "headerl", "headerr", "headerf", "footer",
		"footerl", "footerr", "footerf", NULL
	};
	return IsOneOf(word, kNames);
}


bool
IsSkippedDestination(const std::string& word)
{
	static const char* const kNames[] = {
		"stylesheet", "generator", "listtable", "listoverridetable",
		"rsidtbl", "themedata", "colorschememapping", "latentstyles",
		"datastore", "xmlnstbl", "objdata", "private", "revtbl", "filetbl",
		"template", "operator", "title", "author", "company", "comment",
		"footnote", "annotation", "nonshppict", "bkmkstart", "bkmkend", NULL
	};
	return IsOneOf(word, kNames);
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
GroupEnd(const std::string& source, size_t open)
{
	int depth = 0;
	for (size_t i = open; i < source.size(); i++) {
		if (source[i] == '\\') {
			i++;
		} else if (source[i] == '{') {
			depth++;
		} else if (source[i] == '}') {
			if (--depth == 0)
				return i + 1;
		}
	}
	return source.size();
}


class Parser {
public:
	explicit Parser(const std::string& source)
		:
		fSource(source),
		fStack(1),
		fGroupStart(false),
		fPendingHigh(0),
		fSkipChars(0),
		fRed(-1),
		fGreen(-1),
		fBlue(-1),
		fDefaultFontNumber(-1),
		fFontNumber(-1),
		fPictureDepth(0),
		fPictureStart(0),
		fHighNibble(-1),
		fScaleX(100),
		fScaleY(100),
		fPixelWidth(0),
		fPixelHeight(0),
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

private:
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
	const std::string& source = fSource;
	size_t i = 0;

	while (i < source.size()) {
		char c = source[i];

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
			if (i < source.size())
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
				fPicture.data += static_cast<char>(fHighNibble * 16 + value);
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
	const std::string& source = fSource;
	size_t size = source.size();

	if (!isalpha(static_cast<unsigned char>(source[i]))) {
		_Symbol(i);
		return;
	}

	size_t j = i;
	while (j < size && isalpha(static_cast<unsigned char>(source[j])))
		j++;
	std::string word = source.substr(i, j - i);

	bool hasParam = false;
	int param = 0;
	size_t k = j;
	bool negative = false;
	if (k < size && source[k] == '-') {
		negative = true;
		k++;
	}
	size_t digits = k;
	while (k < size && isdigit(static_cast<unsigned char>(source[k])))
		k++;
	if (k > digits) {
		hasParam = true;
		param = atoi(source.substr(digits, k - digits).c_str());
		if (negative)
			param = -param;
		j = k;
	}
	if (j < size && source[j] == ' ')
		j++;	// the single space delimiter belongs to the control word
	i = j;

	_Word(word, hasParam, param, i);
}


void
Parser::_Symbol(size_t& i)
{
	const std::string& source = fSource;
	char symbol = source[i];
	fGroupStart = false;
	i++;

	State& state = fStack.back();
	switch (symbol) {
		case '*':
			state.starred = true;
			break;
		case '\\':
		case '{':
		case '}':
			if (state.destination == kFieldInstruction)
				fInstruction += symbol;
			else
				_Emit(std::string(1, symbol));
			break;
		case '\'':
		{
			if (i + 1 >= source.size())
				break;
			int high = HexValue(source[i]);
			int low = HexValue(source[i + 1]);
			if (high < 0 || low < 0)
				break;
			unsigned value = static_cast<unsigned>(high * 16 + low);
			if (value >= 0x80 && value <= 0x9F && kCp1252[value - 0x80] != 0)
				value = kCp1252[value - 0x80];
			_EmitChar(value);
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
		size_t count = param > 0 ? static_cast<size_t>(param) : 0;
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
					fFontNumbers[param] = static_cast<int>(fDocument.fonts.size());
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
		unsigned value = static_cast<unsigned>(param < 0 ? param + 65536 : param) & 0xFFFF;
		fSkipChars = 0;
		if (value >= 0xD800 && value <= 0xDBFF) {
			fPendingHigh = value;
		} else if (value >= 0xDC00 && value <= 0xDFFF && fPendingHigh != 0) {
			_EmitChar(0x10000 + ((fPendingHigh - 0xD800) << 10)
				+ (value - 0xDC00));
			fPendingHigh = 0;
		} else
			_EmitChar(value);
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
		fPicture.width = static_cast<int>(static_cast<long>(fPicture.width) * fScaleX / 100);
	if (fScaleY > 0)
		fPicture.height = static_cast<int>(static_cast<long>(fPicture.height) * fScaleY / 100);

	if (fPicture.mime.empty() || fPicture.data.empty()) {
		// A kind that cannot be shown: keep it as it was.
		fPicture.mime.clear();
		fPicture.data = fSource.substr(fPictureStart, end - fPictureStart);
	}

	// The enclosing group decides the format.
	Span span;
	span.format = _CurrentFormat();
	span.picture = static_cast<int>(fDocument.pictures.size());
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
	if (index < 0 || static_cast<size_t>(index) >= fDocument.colors.size())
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
Parser::_EmitChar(unsigned codePoint)
{
	std::string out;
	AppendUtf8(out, codePoint);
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
Number(long value)
{
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%ld", value);
	return buffer;
}


void
AppendEscaped(std::string& out, const std::string& text)
{
	size_t end = text.size();
	size_t i = 0;
	while (i < end) {
		unsigned char c = static_cast<unsigned char>(text[i]);
		if (c == '\n') {
			out += "\\line ";
			i++;
		} else if (c == '\t') {
			out += "\\tab ";
			i++;
		} else if (c == '\\' || c == '{' || c == '}') {
			out += '\\';
			out += static_cast<char>(c);
			i++;
		} else if (c < 32) {
			i++;
		} else if (c < 128) {
			out += static_cast<char>(c);
			i++;
		} else {
			unsigned codePoint = 0;
			size_t length = 0;
			if ((c & 0xE0) == 0xC0) {
				length = 2;
				codePoint = c & 0x1F;
			} else if ((c & 0xF0) == 0xE0) {
				length = 3;
				codePoint = c & 0x0F;
			} else if ((c & 0xF8) == 0xF0) {
				length = 4;
				codePoint = c & 0x07;
			}

			bool valid = length > 0 && i + length <= end;
			for (size_t k = 1; valid && k < length; k++) {
				unsigned char next = static_cast<unsigned char>(text[i + k]);
				if ((next & 0xC0) != 0x80)
					valid = false;
				else
					codePoint = (codePoint << 6) | (next & 0x3F);
			}

			if (!valid) {
				out += '?';
				i++;
				continue;
			}
			i += length;

			if (codePoint == 0xA0) {
				out += "\\~";
			} else if (codePoint > 0xFFFF) {
				codePoint -= 0x10000;
				unsigned high = 0xD800 + (codePoint >> 10);
				unsigned low = 0xDC00 + (codePoint & 0x3FF);
				out += "\\u" + Number(static_cast<long>(high) - 65536) + "?\\u"
					+ Number(static_cast<long>(low) - 65536) + "?";
			} else {
				long value = static_cast<long>(codePoint);
				if (value > 32767)
					value -= 65536;
				out += "\\u" + Number(value) + "?";
			}
		}
	}
}


class Writer {
public:
	explicit Writer(const Document& document)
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

private:
	const Document&		fDocument;
	std::vector<int>	fColors;
};


int
Writer::_Color(int color)
{
	for (size_t i = 1; i < fColors.size(); i++) {
		if (fColors[i] == color)
			return static_cast<int>(i);
	}
	fColors.push_back(color);
	return static_cast<int>(fColors.size()) - 1;
}


std::string
Writer::_Controls(const CharFormat& format)
{
	std::string out = "\\plain";
	int font = format.font >= 0 ? format.font : fDocument.defaultFont;
	out += "\\f" + Number(font >= 0 ? font : 0);
	out += "\\fs" + Number(format.size);
	if (format.bold)
		out += "\\b";
	if (format.italic)
		out += "\\i";
	if (format.underline)
		out += "\\ul";
	if (format.strike)
		out += "\\strike";
	if (format.caps)
		out += "\\caps";
	if (format.smallCaps)
		out += "\\scaps";
	if (format.script == kSuperscript)
		out += "\\super";
	else if (format.script == kSubscript)
		out += "\\sub";
	if (format.color >= 0)
		out += "\\cf" + Number(_Color(format.color));
	if (format.highlight >= 0) {
		int index = _Color(format.highlight);
		out += "\\highlight" + Number(index) + "\\chcbpat" + Number(index);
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
	out += "\\picw" + Number(picture.width / 15) + "\\pich"
		+ Number(picture.height / 15) + "\\picwgoal" + Number(picture.width)
		+ "\\pichgoal" + Number(picture.height) + "\n";
	static const char* const kHex = "0123456789abcdef";
	for (size_t i = 0; i < picture.data.size(); i++) {
		unsigned char c = static_cast<unsigned char>(picture.data[i]);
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
				&& static_cast<size_t>(span.picture) < fDocument.pictures.size()) {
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
	const ParaFormat& format = paragraph.format;
	out += "\\pard";
	if (inTable)
		out += "\\intbl";
	out += "\\plain";
	if (format.align == kCenter)
		out += "\\qc";
	else if (format.align == kRight)
		out += "\\qr";
	else if (format.align == kJustify)
		out += "\\qj";
	if (format.pageBreakBefore)
		out += "\\pagebb";
	if (format.first != 0)
		out += "\\fi" + Number(format.first);
	if (format.left != 0)
		out += "\\li" + Number(format.left);
	if (format.right != 0)
		out += "\\ri" + Number(format.right);
	if (format.before != 0)
		out += "\\sb" + Number(format.before);
	if (format.after != 0)
		out += "\\sa" + Number(format.after);
	if (format.lineSpacing != 0)
		out += "\\sl" + Number(format.lineSpacing) + "\\slmult1";
	for (size_t i = 0; i < format.tabs.size(); i++)
		out += "\\tx" + Number(format.tabs[i]);
	out += ' ';
	_Spans(out, paragraph.spans);
	out += _Controls(paragraph.mark);
}


void
Writer::_Row(std::string& out, const Row& row)
{
	out += "\\trowd\\trgaph40";
	if (row.left != 0)
		out += "\\trleft" + Number(row.left);
	for (size_t i = 0; i < row.cells.size(); i++) {
		const Cell& cell = row.cells[i];
		static const struct { int side; const char* word; } kSides[] = {
			{kTop, "\\clbrdrt"}, {kLeftSide, "\\clbrdrl"},
			{kBottom, "\\clbrdrb"}, {kRightSide, "\\clbrdrr"}
		};
		for (int k = 0; k < 4; k++) {
			if ((cell.borders & kSides[k].side) != 0)
				out += std::string(kSides[k].word) + "\\brdrs\\brdrw10";
		}
		if (cell.shading >= 0)
			out += "\\clcbpat" + Number(_Color(cell.shading));
		out += "\\cellx" + Number(cell.right);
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
			for (size_t row = 0; row < block.rows.size(); row++)
				_Row(body, block.rows[row]);
		} else {
			_Paragraph(body, block.paragraph, false);
			body += "\\par\n";
		}
	}

	std::string out = "{\\rtf1\\ansi\\ansicpg1252\\deff"
		+ Number(fDocument.defaultFont >= 0 ? fDocument.defaultFont : 0)
		+ "\\uc1\n{\\fonttbl";
	if (fDocument.fonts.empty())
		out += "{\\f0\\fnil Arial;}";
	for (size_t i = 0; i < fDocument.fonts.size(); i++) {
		const Font& font = fDocument.fonts[i];
		const char* family = font.family == kRoman ? "\\froman"
			: font.family == kSwiss ? "\\fswiss"
			: font.family == kModern ? "\\fmodern" : "\\fnil";
		out += "{\\f" + Number(static_cast<long>(i)) + family + " ";
		AppendEscaped(out, font.name);
		out += ";}";
	}
	out += "}\n";

	if (fColors.size() > 1) {
		out += "{\\colortbl ";
		for (size_t i = 0; i < fColors.size(); i++) {
			if (fColors[i] >= 0) {
				out += "\\red" + Number((fColors[i] >> 16) & 255) + "\\green"
					+ Number((fColors[i] >> 8) & 255) + "\\blue"
					+ Number(fColors[i] & 255);
			}
			out += ";";
		}
		out += "}\n";
	}

	const Page& page = fDocument.page;
	out += "\\paperw" + Number(page.width) + "\\paperh" + Number(page.height)
		+ "\\margl" + Number(page.left) + "\\margr" + Number(page.right)
		+ "\\margt" + Number(page.top) + "\\margb" + Number(page.bottom) + "\n";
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
		for (size_t k = 0; k < block.rows.size(); k++) {
			const Row& line = block.rows[k];
			for (size_t column = 0; column < line.cells.size(); column++) {
				if (column > 0)
					out += '\t';
				const std::vector<Paragraph>& paragraphs
					= line.cells[column].paragraphs;
				for (size_t j = 0; j < paragraphs.size(); j++) {
					if (j > 0)
						out += ' ';
					AppendPlainText(out, paragraphs[j]);
				}
			}
			out += '\n';
		}
	}
	return out;
}


}	// namespace rtf
