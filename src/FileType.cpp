/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "FileType.h"

#include <ctype.h>
#include <math.h>
#include <string.h>


namespace {

// In the order of the FileType values.
const FileTypeInfo kInfo[] = {
	{FILE_UNKNOWN, "", ICON_PAGE, 0xE4E6EA},
	{FILE_TEXT, "", ICON_LINES, 0xE4E6EA},
	{FILE_MARKDOWN, "MD", ICON_LABEL, 0x1F6FB2},
	{FILE_RTF, "RTF", ICON_LABEL, 0x2B579A},
	{FILE_PDF, "PDF", ICON_LABEL, 0xC42B1C},
	{FILE_PICTURE, "", ICON_PICTURE, 0x7B4FB5},
	{FILE_ARCHIVE, "", ICON_ARCHIVE, 0x8A6234},

	{FILE_JSON, "{}", ICON_LABEL, 0xF2C94C},
	{FILE_XML, "<>", ICON_LABEL, 0xF2994A},
	{FILE_YAML, "YML", ICON_LABEL, 0xB5365C},
	{FILE_INI, "", ICON_GEAR, 0x5F6B7A},
	{FILE_TOML, "TML", ICON_LABEL, 0x9C4221},
	{FILE_CSV, "", ICON_GRID, 0x1E7145},
	{FILE_DIFF, "\xC2\xB1", ICON_LABEL, 0x4B6B2F},
	{FILE_RDEF, "RD", ICON_LABEL, 0x336699},

	{FILE_SHELL, "$_", ICON_LABEL, 0x2E3440},
	{FILE_MAKEFILE, "MK", ICON_LABEL, 0x6D4C9F},
	{FILE_CMAKE, "CM", ICON_LABEL, 0x0F6E5C},
	{FILE_DOCKERFILE, "DK", ICON_LABEL, 0x0B66C2},
	{FILE_POWERSHELL, "PS", ICON_LABEL, 0x1B3F73},
	{FILE_BATCH, "BAT", ICON_LABEL, 0x4A4A4A},
	{FILE_RECIPE, "HP", ICON_LABEL, 0xF2B705},

	{FILE_C, "C", ICON_LABEL, 0x3D5A99},
	{FILE_CPP, "C++", ICON_LABEL, 0x00599C},
	{FILE_HEADER, "H", ICON_LABEL, 0x8E44AD},
	{FILE_PYTHON, "PY", ICON_LABEL, 0x306998},
	{FILE_JAVASCRIPT, "JS", ICON_LABEL, 0xF7DF1E},
	{FILE_TYPESCRIPT, "TS", ICON_LABEL, 0x2F6FC0},
	{FILE_JAVA, "JV", ICON_LABEL, 0xB0471F},
	{FILE_HTML, "<h>", ICON_LABEL, 0xC63D1B},
	{FILE_CSS, "#", ICON_LABEL, 0x5B3A99},
	{FILE_CSHARP, "C#", ICON_LABEL, 0x68217A},
	{FILE_GO, "GO", ICON_LABEL, 0x5DC9E2},
	{FILE_RUST, "RS", ICON_LABEL, 0xDEA584},
	{FILE_PHP, "PHP", ICON_LABEL, 0x5A64A0},
	{FILE_RUBY, "RB", ICON_LABEL, 0x9B111E},
	{FILE_SQL, "", ICON_DATABASE, 0x35628C},
	{FILE_KOTLIN, "KT", ICON_LABEL, 0x6F4BD8},
	{FILE_SWIFT, "SW", ICON_LABEL, 0xF58A42},
	{FILE_LUA, "LUA", ICON_LABEL, 0x23238E},
	{FILE_PERL, "PL", ICON_LABEL, 0x39457E},
	{FILE_R, "R", ICON_LABEL, 0x276DC3},
	{FILE_DART, "DT", ICON_LABEL, 0x0175C2},
	{FILE_JULIA, "JL", ICON_LABEL, 0x9558B2},
	{FILE_FORTRAN, "F90", ICON_LABEL, 0x734F96},
	{FILE_COBOL, "COB", ICON_LABEL, 0x005CA5},
	{FILE_PASCAL, "PAS", ICON_LABEL, 0xD9902B},
	{FILE_ADA, "ADA", ICON_LABEL, 0x02A66B},
	{FILE_HASKELL, "HS", ICON_LABEL, 0x5E5086},
	{FILE_LISP, "LSP", ICON_LABEL, 0x3FA88A},
	{FILE_PROLOG, "PRO", ICON_LABEL, 0x74283C},

	{FILE_JAM, "JAM", ICON_LABEL, 0x8C2F39},
	{FILE_PACKAGE_INFO, "PKG", ICON_LABEL, 0xE8A317},
	{FILE_CATKEYS, "CAT", ICON_LABEL, 0x2E7D6B},
	{FILE_YAB, "YAB", ICON_LABEL, 0x4B4F8C},
	{FILE_REZ, "REZ", ICON_LABEL, 0x44607A},
	{FILE_ASSEMBLY, "ASM", ICON_LABEL, 0x4E4E4E},
	{FILE_LEX_YACC, "LY", ICON_LABEL, 0x7A5230},
	{FILE_M4, "M4", ICON_LABEL, 0x73572B},
	{FILE_AWK, "AWK", ICON_LABEL, 0x3F5F45},
	{FILE_TCL, "TCL", ICON_LABEL, 0xC9D65B},
	{FILE_PO, "PO", ICON_LABEL, 0x7E3F8F},
	{FILE_TEX, "TeX", ICON_LABEL, 0x1F5C5C},
	{FILE_CALENDAR, "CAL", ICON_LABEL, 0xB32D2D},
	{FILE_VCARD, "VC", ICON_LABEL, 0x2D6A9F},
	{FILE_EMAIL, "@", ICON_LABEL, 0xF3E9C6}
};

static_assert(sizeof(kInfo) / sizeof(kInfo[0]) == FILE_TYPE_COUNT,
	"one row for each file type");


struct Match {
	const char*	text;		// lower case
	FileType	type;
};


// Whole names, which win over extensions.
const Match kNames[] = {
	{"makefile", FILE_MAKEFILE}, {"gnumakefile", FILE_MAKEFILE},
	{"cmakelists.txt", FILE_CMAKE}, {"dockerfile", FILE_DOCKERFILE},
	{".profile", FILE_SHELL}, {".bashrc", FILE_SHELL},
	{".bash_profile", FILE_SHELL}, {".zshrc", FILE_SHELL},
	{".env", FILE_INI}, {".gitconfig", FILE_INI},
	{".editorconfig", FILE_INI},
	{"readme", FILE_TEXT}, {"license", FILE_TEXT}, {"copying", FILE_TEXT},
	{"authors", FILE_TEXT}, {"changelog", FILE_TEXT},
	{"jamfile", FILE_JAM}, {"jambase", FILE_JAM}, {"jamrules", FILE_JAM},
	{".packageinfo", FILE_PACKAGE_INFO}, {"packageinfo", FILE_PACKAGE_INFO},
	{"makefile.in", FILE_MAKEFILE}, {"configure.in", FILE_M4}
};


const Match kExtensions[] = {
	{"txt", FILE_TEXT}, {"text", FILE_TEXT}, {"log", FILE_TEXT},
	{"md", FILE_MARKDOWN}, {"markdown", FILE_MARKDOWN},
	{"mdown", FILE_MARKDOWN}, {"mkd", FILE_MARKDOWN},
	{"rtf", FILE_RTF}, {"pdf", FILE_PDF},
	{"png", FILE_PICTURE}, {"jpg", FILE_PICTURE}, {"jpeg", FILE_PICTURE},
	{"gif", FILE_PICTURE}, {"bmp", FILE_PICTURE}, {"webp", FILE_PICTURE},
	{"tif", FILE_PICTURE}, {"tiff", FILE_PICTURE}, {"ico", FILE_PICTURE},
	{"hvif", FILE_PICTURE},
	{"zip", FILE_ARCHIVE}, {"hpkg", FILE_ARCHIVE}, {"tar", FILE_ARCHIVE},
	{"gz", FILE_ARCHIVE}, {"tgz", FILE_ARCHIVE}, {"bz2", FILE_ARCHIVE},
	{"xz", FILE_ARCHIVE}, {"zst", FILE_ARCHIVE}, {"7z", FILE_ARCHIVE},
	{"rar", FILE_ARCHIVE}, {"jar", FILE_ARCHIVE},

	{"json", FILE_JSON}, {"jsonc", FILE_JSON},
	{"xml", FILE_XML}, {"xsd", FILE_XML}, {"xsl", FILE_XML},
	{"svg", FILE_XML}, {"plist", FILE_XML},
	{"yaml", FILE_YAML}, {"yml", FILE_YAML},
	{"ini", FILE_INI}, {"cfg", FILE_INI}, {"conf", FILE_INI},
	{"properties", FILE_INI}, {"env", FILE_INI},
	{"toml", FILE_TOML},
	{"csv", FILE_CSV}, {"tsv", FILE_CSV},
	{"diff", FILE_DIFF}, {"patch", FILE_DIFF}, {"patchset", FILE_DIFF},
	{"rdef", FILE_RDEF}, {"config", FILE_INI},

	{"sh", FILE_SHELL}, {"bash", FILE_SHELL}, {"zsh", FILE_SHELL},
	{"mk", FILE_MAKEFILE}, {"mak", FILE_MAKEFILE}, {"am", FILE_MAKEFILE},
	{"cmake", FILE_CMAKE},
	{"ps1", FILE_POWERSHELL}, {"psm1", FILE_POWERSHELL},
	{"bat", FILE_BATCH}, {"cmd", FILE_BATCH},
	{"recipe", FILE_RECIPE},

	{"c", FILE_C},
	{"cpp", FILE_CPP}, {"cc", FILE_CPP}, {"cxx", FILE_CPP},
	{"h", FILE_HEADER}, {"hpp", FILE_HEADER}, {"hh", FILE_HEADER},
	{"py", FILE_PYTHON}, {"pyw", FILE_PYTHON},
	{"js", FILE_JAVASCRIPT}, {"mjs", FILE_JAVASCRIPT},
	{"cjs", FILE_JAVASCRIPT}, {"jsx", FILE_JAVASCRIPT},
	{"ts", FILE_TYPESCRIPT}, {"tsx", FILE_TYPESCRIPT},
	{"java", FILE_JAVA},
	{"html", FILE_HTML}, {"htm", FILE_HTML},
	{"css", FILE_CSS}, {"scss", FILE_CSS}, {"less", FILE_CSS},
	{"cs", FILE_CSHARP}, {"go", FILE_GO}, {"rs", FILE_RUST},
	{"php", FILE_PHP}, {"rb", FILE_RUBY}, {"sql", FILE_SQL},
	{"kt", FILE_KOTLIN}, {"kts", FILE_KOTLIN}, {"swift", FILE_SWIFT},
	{"lua", FILE_LUA}, {"pl", FILE_PERL}, {"pm", FILE_PERL},
	{"r", FILE_R},
	{"dart", FILE_DART}, {"jl", FILE_JULIA},
	{"f", FILE_FORTRAN}, {"f77", FILE_FORTRAN}, {"f90", FILE_FORTRAN},
	{"f95", FILE_FORTRAN}, {"f03", FILE_FORTRAN}, {"f08", FILE_FORTRAN},
	{"for", FILE_FORTRAN},
	{"cob", FILE_COBOL}, {"cbl", FILE_COBOL}, {"cobol", FILE_COBOL},
	{"cpy", FILE_COBOL},
	{"pas", FILE_PASCAL}, {"pp", FILE_PASCAL}, {"dpr", FILE_PASCAL},
	{"lpr", FILE_PASCAL},
	{"adb", FILE_ADA}, {"ads", FILE_ADA}, {"ada", FILE_ADA},
	{"hs", FILE_HASKELL}, {"lhs", FILE_HASKELL},
	{"lisp", FILE_LISP}, {"lsp", FILE_LISP}, {"cl", FILE_LISP},
	{"el", FILE_LISP}, {"scm", FILE_LISP},
	{"pro", FILE_PROLOG}, {"prolog", FILE_PROLOG},

	{"jam", FILE_JAM}, {"packageinfo", FILE_PACKAGE_INFO},
	{"catkeys", FILE_CATKEYS}, {"yab", FILE_YAB},
	{"s", FILE_ASSEMBLY}, {"asm", FILE_ASSEMBLY}, {"nasm", FILE_ASSEMBLY},
	{"l", FILE_LEX_YACC}, {"ll", FILE_LEX_YACC}, {"y", FILE_LEX_YACC},
	{"yy", FILE_LEX_YACC}, {"m4", FILE_M4}, {"ac", FILE_M4},
	{"awk", FILE_AWK}, {"tcl", FILE_TCL}, {"po", FILE_PO}, {"pot", FILE_PO},
	{"tex", FILE_TEX}, {"sty", FILE_TEX}, {"bib", FILE_TEX},
	{"ics", FILE_CALENDAR}, {"ifb", FILE_CALENDAR}, {"ical", FILE_CALENDAR},
	{"icalendar", FILE_CALENDAR}, {"vcf", FILE_VCARD}, {"vcard", FILE_VCARD},
	{"eml", FILE_EMAIL}
};


// Haiku's generic type for sources in many languages.
const char* const kSourceMime = "text/x-source-code";


const Match kMimes[] = {
	{"text/plain", FILE_TEXT}, {kSourceMime, FILE_CPP},
	{"text/markdown", FILE_MARKDOWN}, {"text/x-markdown", FILE_MARKDOWN},
	{"text/rtf", FILE_RTF}, {"application/rtf", FILE_RTF},
	{"application/pdf", FILE_PDF},
	{"application/zip", FILE_ARCHIVE}, {"application/gzip", FILE_ARCHIVE},
	{"application/x-tar", FILE_ARCHIVE},
	{"application/x-vnd.haiku-package", FILE_ARCHIVE},

	{"application/json", FILE_JSON}, {"text/json", FILE_JSON},
	{"text/xml", FILE_XML}, {"application/xml", FILE_XML},
	{"text/yaml", FILE_YAML}, {"text/x-yaml", FILE_YAML},
	{"application/yaml", FILE_YAML}, {"application/x-yaml", FILE_YAML},
	{"application/toml", FILE_TOML}, {"text/csv", FILE_CSV},
	{"text/x-patch", FILE_DIFF}, {"text/x-diff", FILE_DIFF},
	{"text/x-vnd.be.resourcedef", FILE_RDEF},

	{"text/x-shellscript", FILE_SHELL}, {"application/x-shellscript", FILE_SHELL},
	{"text/x-makefile", FILE_MAKEFILE},
	{"text/x-python", FILE_PYTHON}, {"text/x-script.python", FILE_PYTHON},
	{"text/javascript", FILE_JAVASCRIPT}, {"application/javascript", FILE_JAVASCRIPT},
	{"text/html", FILE_HTML}, {"text/css", FILE_CSS},

	{"text/x-jamfile", FILE_JAM}, {"text/x-rez", FILE_REZ},
	{"text/x-tex", FILE_TEX}, {"application/x-tex", FILE_TEX},
	{"text/calendar", FILE_CALENDAR},
	{"text/vcard", FILE_VCARD}, {"text/x-vcard", FILE_VCARD},
	{"text/x-email", FILE_EMAIL}, {"text/x-partial-email", FILE_EMAIL},
	{"text/x-vnd.be-maildraft", FILE_EMAIL}, {"message/rfc822", FILE_EMAIL}
};


std::string
Lower(const char* text)
{
	std::string lower(text);
	for (size_t i = 0; i < lower.size(); i++)
		lower[i] = static_cast<char>(tolower(static_cast<unsigned char>(lower[i])));
	return lower;
}


template<size_t N>
FileType
Find(const Match (&table)[N], const std::string& text)
{
	for (size_t i = 0; i < N; i++) {
		if (text == table[i].text)
			return table[i].type;
	}
	return FILE_UNKNOWN;
}


// Whether the start of an ".r" file shows resources rather than the R language.
bool
LooksLikeRez(const std::string& start)
{
	const char* const kLineStarts[] = {"resource '", "type '", "data '",
		"#include <Types.r>", "#include \"Types.r\""};
	for (size_t i = 0; i < sizeof(kLineStarts) / sizeof(kLineStarts[0]); i++) {
		size_t at = start.find(kLineStarts[i]);
		while (at != std::string::npos) {
			if (at == 0 || start[at - 1] == '\n')
				return true;
			at = start.find(kLineStarts[i], at + 1);
		}
	}
	return false;
}


double
Luminance(uint32_t color)
{
	double sum = 0;
	const double weights[3] = {0.2126, 0.7152, 0.0722};
	for (int i = 0; i < 3; i++) {
		double part = ((color >> (16 - 8 * i)) & 0xFF) / 255.0;
		part = part <= 0.03928 ? part / 12.92
			: pow((part + 0.055) / 1.055, 2.4);
		sum += weights[i] * part;
	}
	return sum;
}


}	// namespace


FileType
FileTypeForName(const char* name)
{
	if (name == NULL)
		return FILE_UNKNOWN;
	std::string lower = Lower(name);

	FileType type = Find(kNames, lower);
	if (type != FILE_UNKNOWN)
		return type;
	if (lower.compare(0, 11, "dockerfile.") == 0)
		return FILE_DOCKERFILE;

	size_t dot = lower.rfind('.');
	if (dot == std::string::npos || dot == 0)
		return FILE_UNKNOWN;
	return Find(kExtensions, lower.substr(dot + 1));
}


FileType
FileTypeForFirstLine(const std::string& line)
{
	if (line.compare(0, 2, "#!") != 0)
		return FILE_UNKNOWN;

	// The program's name without its folder; after "env", the next word that
	// is not an option.
	std::string program;
	size_t position = 2;
	while (position < line.size()) {
		size_t start = line.find_first_not_of(" \t", position);
		if (start == std::string::npos)
			break;
		size_t end = line.find_first_of(" \t\r\n", start);
		if (end == std::string::npos)
			end = line.size();
		std::string word = line.substr(start, end - start);
		position = end + 1;
		if (!program.empty() && (word[0] == '-'
				|| word.find('=') != std::string::npos)) {
			continue;
		}
		program = word.substr(word.rfind('/') + 1);
		if (program != "env")
			break;
	}

	// "python3.10" is "python".
	size_t digits = program.find_first_of("0123456789");
	if (digits != std::string::npos)
		program.erase(digits);

	const Match programs[] = {
		{"sh", FILE_SHELL}, {"bash", FILE_SHELL}, {"zsh", FILE_SHELL},
		{"dash", FILE_SHELL}, {"ksh", FILE_SHELL},
		{"python", FILE_PYTHON}, {"node", FILE_JAVASCRIPT},
		{"perl", FILE_PERL}, {"ruby", FILE_RUBY}, {"php", FILE_PHP},
		{"lua", FILE_LUA}, {"make", FILE_MAKEFILE}, {"pwsh", FILE_POWERSHELL},
		{"rscript", FILE_R}, {"awk", FILE_AWK}, {"gawk", FILE_AWK},
		{"tclsh", FILE_TCL}, {"wish", FILE_TCL}, {"yab", FILE_YAB},
		{"jam", FILE_JAM}, {"julia", FILE_JULIA}, {"dart", FILE_DART},
		{"swipl", FILE_PROLOG}, {"sbcl", FILE_LISP}, {"guile", FILE_LISP}
	};
	return Find(programs, Lower(program.c_str()));
}


FileType
FileTypeForMime(const std::string& mime)
{
	std::string lower = Lower(mime.c_str());
	FileType type = Find(kMimes, lower);
	if (type != FILE_UNKNOWN)
		return type;
	if (lower.compare(0, 6, "image/") == 0)
		return FILE_PICTURE;
	// Any other kind of text is at least text.
	return lower.compare(0, 5, "text/") == 0 ? FILE_TEXT : FILE_UNKNOWN;
}


bool
FileTypeNeedsContents(const char* name)
{
	FileType type = FileTypeForName(name);
	return name != NULL && (type == FILE_UNKNOWN || type == FILE_R);
}


FileType
DetectFileType(const char* name, const std::string& mime, const std::string& start)
{
	FileType type = FileTypeForName(name);
	if (!FileTypeNeedsContents(name))
		return type;
	FileType byMime = FileTypeForMime(mime);
	if (type == FILE_R)
		return byMime == FILE_REZ || LooksLikeRez(start) ? FILE_REZ : FILE_R;

	// The rich text editor can only open what really is RTF.
	if (byMime == FILE_RTF && start.compare(0, 5, "{\\rtf") != 0)
		byMime = FILE_UNKNOWN;
	bool vague = byMime == FILE_UNKNOWN || byMime == FILE_TEXT
		|| Lower(mime.c_str()) == kSourceMime;
	if (!vague)
		return byMime;

	// A "#!" line says more than "text" or "source code".
	if (strchr(name, '.') == NULL) {
		type = FileTypeForFirstLine(start.substr(0, start.find('\n')));
		if (type != FILE_UNKNOWN)
			return type;
	}
	return byMime;
}


const FileTypeInfo&
InfoFor(FileType type)
{
	if (type < 0 || type >= FILE_TYPE_COUNT)
		type = FILE_UNKNOWN;
	return kInfo[type];
}


std::vector<std::string>
NamesOfType(FileType type)
{
	std::vector<std::string> names;
	for (size_t i = 0; i < sizeof(kNames) / sizeof(kNames[0]); i++) {
		if (kNames[i].type == type)
			names.push_back(kNames[i].text);
	}
	for (size_t i = 0; i < sizeof(kExtensions) / sizeof(kExtensions[0]); i++) {
		if (kExtensions[i].type == type)
			names.push_back(std::string("*.") + kExtensions[i].text);
	}
	return names;
}


bool
LooksBinary(const char* data, size_t length)
{
	// A PDF can begin with plain text.
	if (length >= 5 && memcmp(data, "%PDF-", 5) == 0)
		return true;

	size_t controls = 0;
	for (size_t i = 0; i < length; i++) {
		unsigned char c = static_cast<unsigned char>(data[i]);
		if (c == 0)
			return true;
		// Backspace to carriage return, and escape, turn up in text files.
		if ((c < 32 && !(c >= 8 && c <= 13) && c != 27) || c == 127)
			controls++;
	}
	return controls > length / 10;
}


// The documents that are read as much as they are written: the preview of Markdown, and the
// page of rich text.
bool
HasReadingMode(FileType type)
{
	return type == FILE_MARKDOWN || type == FILE_RTF;
}


NameProblem
CheckFileName(const std::string& name)
{
	// The longest name Haiku stores, without the end of string.
	const size_t kMaxName = 255;
	if (name.empty())
		return NAME_EMPTY;
	if (name.find('/') != std::string::npos)
		return NAME_HAS_SLASH;
	if (name == "." || name == "..")
		return NAME_IS_DOTS;
	if (name.size() > kMaxName)
		return NAME_TOO_LONG;
	return NAME_OK;
}


double
ContrastRatio(uint32_t a, uint32_t b)
{
	double first = Luminance(a);
	double second = Luminance(b);
	if (first < second) {
		double swap = first;
		first = second;
		second = swap;
	}
	return (first + 0.05) / (second + 0.05);
}


uint32_t
TextColorOn(uint32_t background)
{
	return ContrastRatio(background, 0xFFFFFF)
		>= ContrastRatio(background, 0x000000) ? 0xFFFFFF : 0x000000;
}
