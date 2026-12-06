/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "Highlight.h"

#include <ctype.h>
#include <string.h>

#include <set>
#include <string>


namespace {

// The text being colored. Reading past the end gives 0.
struct Source {
	const char*				text;
	size_t					length;
	std::vector<uint8_t>&	kinds;

	char At(size_t i) const { return i < length ? text[i] : '\0'; }

	bool Has(size_t i, const char* word) const
	{
		size_t size = strlen(word);
		return size > 0 && i + size <= length
			&& memcmp(text + i, word, size) == 0;
	}

	void Paint(size_t from, size_t to, SyntaxKind kind)
	{
		for (size_t i = from; i < to && i < length; i++)
			kinds[i] = static_cast<uint8_t>(kind);
	}

	size_t LineEnd(size_t i) const
	{
		while (i < length && text[i] != '\n')
			i++;
		return i;
	}

	// Just past the next `word`, or the end of the text.
	size_t Past(size_t i, const char* word) const
	{
		for (; i < length; i++) {
			if (Has(i, word))
				return i + strlen(word);
		}
		return length;
	}

	size_t SkipBlanks(size_t i) const
	{
		while (At(i) == ' ' || At(i) == '\t')
			i++;
		return i;
	}

	bool StartsLine(size_t i) const
	{
		while (i > 0 && (text[i - 1] == ' ' || text[i - 1] == '\t'))
			i--;
		return i == 0 || text[i - 1] == '\n';
	}

	bool AfterBlank(size_t i) const
	{
		return i == 0 || isspace(static_cast<unsigned char>(text[i - 1]));
	}
};


bool
IsDigit(char c)
{
	return c >= '0' && c <= '9';
}


// Letters, digits, "_" and anything beyond ASCII.
bool
IsWord(char c)
{
	unsigned char byte = static_cast<unsigned char>(c);
	return isalnum(byte) || byte == '_' || byte >= 0x80;
}


bool
IsWordStart(char c)
{
	return IsWord(c) && !IsDigit(c);
}


std::string
Lower(std::string text)
{
	for (size_t i = 0; i < text.size(); i++)
		text[i] = static_cast<char>(tolower(static_cast<unsigned char>(text[i])));
	return text;
}


// Just past the quote that closes the one at `i`. A string that may not span
// lines ends with its line.
size_t
StringEnd(const Source& source, size_t i, bool multiline, bool escapes = true)
{
	char quote = source.At(i);
	for (i++; i < source.length; i++) {
		char c = source.text[i];
		if (c == '\\' && escapes) {
			i++;
			continue;
		}
		if (c == quote)
			return i + 1;
		if (c == '\n' && !multiline)
			return i;
	}
	return source.length;
}


size_t
NumberEnd(const Source& source, size_t i)
{
	for (i++; i < source.length; i++) {
		char c = source.text[i];
		if (isalnum(static_cast<unsigned char>(c)) || c == '_')
			continue;
		if (c == '.' && IsDigit(source.At(i + 1)))
			continue;
		if ((c == '+' || c == '-') && (source.text[i - 1] == 'e'
				|| source.text[i - 1] == 'E') && IsDigit(source.At(i + 1))) {
			continue;
		}
		break;
	}
	return i;
}


// $name, ${...}, $(...) or a special one such as $?.
size_t
VariableEnd(const Source& source, size_t i)
{
	char next = source.At(i + 1);
	if (next == '{' || next == '(') {
		char close = next == '{' ? '}' : ')';
		int depth = 0;
		for (i++; i < source.length && source.text[i] != '\n'; i++) {
			if (source.text[i] == next)
				depth++;
			else if (source.text[i] == close && --depth == 0)
				return i + 1;
		}
		return i;
	}
	if (IsWord(next)) {
		for (i++; IsWord(source.At(i)); i++)
			;
		return i;
	}
	if (next != '\0' && strchr("?!#@*$<^-", next) != NULL)
		return i + 2;
	return i + 1;
}


// #pragma mark - programming languages and scripts


struct Language {
	const char*	keywords;
	const char*	types;
	const char*	constants;
	const char*	lineComment;	// NULL if none
	const char*	lineComment2;
	const char*	blockStart;		// NULL if none
	const char*	blockEnd;
	const char*	quotes;
	unsigned	flags;
	const char*	blockStart2;	// a second kind of block comment, or NULL
	const char*	blockEnd2;

	Language()
		:
		keywords(""), types(""), constants(""), lineComment(NULL),
		lineComment2(NULL), blockStart(NULL), blockEnd(NULL), quotes(""),
		flags(0), blockStart2(NULL), blockEnd2(NULL)
	{
	}

	Language(const char* keywords, const char* types, const char* constants,
		const char* lineComment, const char* lineComment2,
		const char* blockStart, const char* blockEnd, const char* quotes,
		unsigned flags, const char* blockStart2 = NULL,
		const char* blockEnd2 = NULL)
		:
		keywords(keywords), types(types), constants(constants),
		lineComment(lineComment), lineComment2(lineComment2),
		blockStart(blockStart), blockEnd(blockEnd), quotes(quotes),
		flags(flags), blockStart2(blockStart2), blockEnd2(blockEnd2)
	{
	}
};


enum {
	PREPROCESSOR	= 1 << 0,	// "#..." lines
	DECORATORS		= 1 << 1,	// "@name"
	DOLLARS			= 1 << 2,	// "$name" variables
	CAPITAL_TYPES	= 1 << 3,	// CapitalizedNames are types
	TRIPLE_QUOTES	= 1 << 4,
	ANY_CASE		= 1 << 5,	// keywords in any case
	COMMENT_AFTER_BLANK = 1 << 6,	// "#" inside a word is not a comment
	HERE_DOCUMENTS	= 1 << 7,
	CALLS			= 1 << 8,	// "name(" is a function
	LIFETIMES		= 1 << 9,	// Rust's 'a
	MULTILINE_STRINGS = 1 << 10,
	LINE_COMMANDS	= 1 << 11,	// keywords only begin lines (Dockerfile)
	PERCENTS		= 1 << 12,	// %NAME% (batch files)
	REM_COMMENTS	= 1 << 13,	// lines starting with "rem"
	DASHED_WORDS	= 1 << 14	// end-if, call-with-current-continuation
};


const char* const kCWords
	= "auto break case const continue default do else enum extern for goto if "
	"inline register restrict return sizeof static struct switch typedef union "
	"volatile while";
const char* const kCppWords
	= "alignas alignof auto break case catch class const constexpr const_cast "
	"continue co_await co_return co_yield decltype default delete do "
	"dynamic_cast else enum explicit export extern final for friend goto if "
	"inline mutable namespace new noexcept operator override private protected "
	"public register reinterpret_cast requires return sizeof static "
	"static_assert static_cast struct switch template this throw try typedef "
	"typeid typename union using virtual volatile while concept";
const char* const kCTypes
	= "bool char double float int long short signed unsigned void wchar_t "
	"char16_t char32_t size_t ssize_t off_t int8_t int16_t int32_t int64_t "
	"uint8_t uint16_t uint32_t uint64_t int8 int16 int32 int64 uint8 uint16 "
	"uint32 uint64 status_t";
const char* const kCConstants = "true false NULL nullptr";

const char* const kJsWords
	= "as async await break case catch class const continue debugger default "
	"delete do else export extends finally for from function get if import in "
	"instanceof let new of return set static super switch this throw try typeof "
	"var void while with yield";
const char* const kTsWords
	= "as async await break case catch class const continue debugger default "
	"delete do else export extends finally for from function get if import in "
	"instanceof let new of return set static super switch this throw try typeof "
	"var void while with yield abstract declare enum implements interface keyof "
	"namespace private protected public readonly type";
const char* const kTsTypes
	= "any boolean never number object string symbol unknown void bigint";
const char* const kJsConstants = "true false null undefined NaN Infinity";

const char* const kJavaWords
	= "abstract assert break case catch class const continue default do else "
	"enum extends final finally for goto if implements import instanceof "
	"interface native new package private protected public record return static "
	"strictfp super switch synchronized this throw throws transient try var "
	"volatile while yield";
const char* const kJavaTypes
	= "boolean byte char double float int long short void";

const char* const kCSharpWords
	= "abstract as async await base break case catch checked class const "
	"continue default delegate do else enum event explicit extern finally fixed "
	"for foreach goto if implicit in interface internal is lock namespace new "
	"operator out override params private protected public readonly record ref "
	"return sealed sizeof stackalloc static struct switch this throw try typeof "
	"unchecked unsafe using var virtual volatile while get set";
const char* const kCSharpTypes
	= "bool byte char decimal double float int long object sbyte short string "
	"uint ulong ushort void dynamic";

const char* const kGoWords
	= "break case chan const continue default defer else fallthrough for func "
	"go goto if import interface map package range return select struct switch "
	"type var";
const char* const kGoTypes
	= "any bool byte complex64 complex128 error float32 float64 int int8 int16 "
	"int32 int64 rune string uint uint8 uint16 uint32 uint64 uintptr";

const char* const kRustWords
	= "as async await break const continue crate dyn else enum extern fn for if "
	"impl in let loop match mod move mut pub ref return self static struct super "
	"trait type unsafe use where while";
const char* const kRustTypes
	= "bool char f32 f64 i8 i16 i32 i64 i128 isize str u8 u16 u32 u64 u128 "
	"usize Self";

const char* const kPhpWords
	= "abstract and array as break callable case catch class clone const "
	"continue declare default do echo else elseif empty enum extends final "
	"finally fn for foreach function global if implements include include_once "
	"instanceof interface isset list match namespace new or print private "
	"protected public readonly require require_once return static switch throw "
	"trait try unset use var while xor yield";
const char* const kPhpTypes = "bool float int string void mixed object";

const char* const kSwiftWords
	= "actor any as associatedtype async await break case catch class continue "
	"default defer deinit do else enum extension fallthrough fileprivate for "
	"func guard if import in init inout internal is let open operator private "
	"protocol public repeat return self static struct subscript super switch "
	"throw throws try typealias var where while";

const char* const kKotlinWords
	= "abstract actual annotation as break by catch class companion const "
	"constructor continue crossinline data do else enum expect final finally "
	"for fun if import in infix init inline inner interface internal is "
	"lateinit noinline object open operator out override package private "
	"protected public reified return sealed super suspend tailrec this throw "
	"try typealias val var vararg when where while";

const char* const kPythonWords
	= "and as assert async await break class continue def del elif else except "
	"finally for from global if import in is lambda match case nonlocal not or "
	"pass raise return try while with yield self";
const char* const kPythonTypes
	= "bool bytes complex dict float frozenset int list object set str tuple";

const char* const kRubyWords
	= "alias and begin break case class def defined do else elsif end ensure "
	"for if in module next not or redo rescue retry return self super then "
	"undef unless until when while yield require attr_accessor attr_reader";

const char* const kLuaWords
	= "and break do else elseif end for function goto if in local not or repeat "
	"return then until while";

const char* const kSqlWords
	= "add all alter and any as asc begin between by case check column commit "
	"constraint create cross database default delete desc distinct drop else "
	"end except exists foreign from full group having if in index inner insert "
	"intersect into is join key left like limit not offset on or order outer "
	"primary references replace returning right rollback select set table then "
	"transaction trigger union unique update values view when where with";
const char* const kSqlTypes
	= "bigint binary blob boolean char date datetime decimal double float int "
	"integer json numeric real serial smallint text time timestamp uuid varchar";

const char* const kPerlWords
	= "and chomp cmp defined die do each else elsif eq foreach for ge gt if "
	"keys last le local lt my ne next not or our package print printf push "
	"return shift sub unless until use require values while";

const char* const kRWords
	= "break else for function if in next repeat return while library require";

const char* const kShellWords
	= "alias break case cd continue declare do done echo elif else esac eval "
	"exec exit export fi for function getopts if in local printf read readonly "
	"return select set shift source test then trap umask unset until wait while";

const char* const kMakeWords
	= "include -include sinclude ifeq ifneq ifdef ifndef else endif define "
	"endef export unexport override vpath";

const char* const kCMakeWords
	= "if elseif else endif foreach endforeach while endwhile function "
	"endfunction macro endmacro return break continue";
const char* const kCMakeConstants = "on off true false and or not";

const char* const kDockerWords
	= "add arg cmd copy entrypoint env expose from healthcheck label maintainer "
	"onbuild run shell stopsignal user volume workdir";

const char* const kPowerShellWords
	= "begin break catch class continue data do else elseif end enum exit "
	"filter finally for foreach from function if in param process return switch "
	"throw trap try until using while";

const char* const kBatchWords
	= "call cd choice cls copy del dir do echo else endlocal exist exit for "
	"goto if in mkdir move not pause popd pushd ren rmdir set setlocal shift "
	"start title type";

const char* const kRdefWords = "resource type enum message array import";

const char* const kJamWords
	= "actions bind break case continue else for if in include local on return "
	"rule switch while";

const char* const kYabWords
	= "and break case clear close continue default dim do draw else elsif end "
	"endif export fi for gosub goto if import input local mouse next not open "
	"or print read repeat return static step sub switch then to until wait "
	"wend while window button message sleep";

const char* const kRezWords
	= "resource type data enum string pstring cstring integer longint byte char "
	"boolean array switch case key fill align hex include read";

const char* const kAssemblyWords
	= "adc add and call cmp cpuid dec div hlt idiv imul inc int iret ja jae jb "
	"jbe je jg jge jl jle jmp jne jnz jz lea leave loop mov movl movq movzx mul "
	"neg nop not or out pop popq push pushq ret rol ror sal sar sbb shl shr sub "
	"syscall test xchg xor bl bx ldr str stp ldp svc";

const char* const kM4Words
	= "define ifdef ifelse include if then else elif fi for do done case esac";

const char* const kAwkWords
	= "BEGIN END break continue delete do else exit for function getline if in "
	"next print printf return while";

const char* const kTclWords
	= "after append array break catch continue else elseif error eval exit expr "
	"for foreach global if incr lappend lindex list proc puts return set source "
	"string switch unset upvar variable while";

const char* const kDartWords
	= "abstract as assert async await base break case catch class const continue "
	"covariant default deferred do dynamic else enum export extends extension "
	"external factory final finally for get hide if implements import in "
	"interface is late library mixin new on operator part required rethrow "
	"return sealed set show static super switch sync this throw try typedef var "
	"void when while with yield";
const char* const kDartTypes
	= "bool double Duration Future int Iterable List Map Never Null num Object "
	"Set Stream String";

const char* const kJuliaWords
	= "abstract baremodule begin break catch const continue do else elseif end "
	"export finally for function global if import in isa let local macro module "
	"mutable primitive quote return struct try type using where while";
const char* const kJuliaTypes
	= "Any Array Bool Char Complex Dict Float16 Float32 Float64 Int Int8 Int16 "
	"Int32 Int64 Matrix Nothing Number Rational Set String Symbol Tuple UInt "
	"UInt8 UInt16 UInt32 UInt64 Vector";

const char* const kFortranWords
	= "allocatable allocate and associate call case class close common contains "
	"continue cycle data deallocate default dimension do else elseif end endif "
	"enddo endprogram exit external format function go goto if implicit in "
	"inout intent interface kind module namelist none not nullify only open or "
	"parameter pointer print private program public read recursive result "
	"return rewind save select stop subroutine target then to type use where "
	"while write";
const char* const kFortranTypes
	= "character complex double integer logical precision real";

const char* const kCobolWords
	= "accept add address advancing after all and at author by call cancel close "
	"compute continue copy data delete display divide division else end-add "
	"end-call end-compute end-evaluate end-if end-multiply end-perform end-read "
	"end-subtract end-write environment evaluate exit file file-control fd "
	"from giving go goback identification if in input into invalid is key "
	"linkage local-storage move multiply not occurs of open or organization "
	"output perform procedure program-id read redefines section select "
	"sequential set stop subtract then through times to until using value "
	"varying when working-storage write";
const char* const kCobolTypes
	= "binary comp comp-1 comp-2 comp-3 packed-decimal pic picture usage";
const char* const kCobolConstants
	= "high-value high-values low-value low-values quote quotes space spaces "
	"zero zeroes zeros";

const char* const kPascalWords
	= "and array as asm begin case class const constructor destructor div do "
	"downto else end except exports file finalization finally for function goto "
	"if implementation in inherited initialization inline interface is label "
	"library mod not object of on operator or packed private procedure program "
	"property protected public raise record repeat set shl shr then to try type "
	"unit until uses var while with xor";
const char* const kPascalTypes
	= "boolean byte cardinal char double extended integer int64 longint "
	"pointer real shortint single smallint string text word";

const char* const kAdaWords
	= "abort abs abstract accept access aliased all and array at begin body case "
	"constant declare delay delta digits do else elsif end entry exception exit "
	"for function generic goto if in interface is limited loop mod new not null "
	"of or others out overriding package pragma private procedure protected "
	"raise range record rem renames requeue return reverse select separate some "
	"subtype synchronized tagged task terminate then type until use when while "
	"with xor";
const char* const kAdaTypes
	= "boolean character duration float integer natural positive string "
	"wide_string";

const char* const kHaskellWords
	= "as case class data default deriving do else family forall foreign hiding "
	"if import in infix infixl infixr instance let module newtype of qualified "
	"then type where";
const char* const kHaskellTypes
	= "Bool Char Double Either Float Int Integer IO Maybe Ordering String";

const char* const kLispWords
	= "and begin case cond declare defclass defconstant define define-syntax "
	"defmacro defmethod defgeneric defpackage defparameter defstruct "
	"deftype defun defvar do dolist dotimes flet function if in-package labels "
	"lambda let let* letrec loop not or progn quote require return setf setq "
	"unless when";

const char* const kPrologWords
	= "discontiguous dynamic ensure_loaded initialization is mod module not "
	"rem table use_module";

const char* const kPoWords = "msgctxt msgid msgid_plural msgstr";


bool
LanguageFor(FileType type, Language& language)
{
	const unsigned cLike = CALLS;
	switch (type) {
		case FILE_C:
			language = Language{kCWords, kCTypes, kCConstants, "//", NULL,
				"/*", "*/", "\"'", cLike | PREPROCESSOR};
			return true;
		case FILE_CPP:
		case FILE_HEADER:
			language = Language{kCppWords, kCTypes, kCConstants, "//", NULL,
				"/*", "*/", "\"'", cLike | PREPROCESSOR};
			return true;
		case FILE_JAVASCRIPT:
			language = Language{kJsWords, "", kJsConstants, "//", NULL,
				"/*", "*/", "\"'`", cLike | CAPITAL_TYPES};
			return true;
		case FILE_TYPESCRIPT:
			language = Language{kTsWords, kTsTypes, kJsConstants, "//", NULL,
				"/*", "*/", "\"'`", cLike | CAPITAL_TYPES | DECORATORS};
			return true;
		case FILE_JAVA:
			language = Language{kJavaWords, kJavaTypes, "true false null", "//",
				NULL, "/*", "*/", "\"'",
				cLike | CAPITAL_TYPES | DECORATORS | TRIPLE_QUOTES};
			return true;
		case FILE_CSHARP:
			language = Language{kCSharpWords, kCSharpTypes, "true false null",
				"//", NULL, "/*", "*/", "\"'",
				cLike | CAPITAL_TYPES | PREPROCESSOR};
			return true;
		case FILE_GO:
			language = Language{kGoWords, kGoTypes, "true false nil iota", "//",
				NULL, "/*", "*/", "\"'`", cLike};
			return true;
		case FILE_RUST:
			language = Language{kRustWords, kRustTypes, "true false", "//",
				NULL, "/*", "*/", "\"'", cLike | CAPITAL_TYPES | LIFETIMES};
			return true;
		case FILE_PHP:
			language = Language{kPhpWords, kPhpTypes, "true false null", "//",
				"#", "/*", "*/", "\"'",
				cLike | DOLLARS | ANY_CASE | MULTILINE_STRINGS};
			return true;
		case FILE_SWIFT:
			language = Language{kSwiftWords, "", "true false nil", "//", NULL,
				"/*", "*/", "\"",
				cLike | CAPITAL_TYPES | DECORATORS | TRIPLE_QUOTES};
			return true;
		case FILE_KOTLIN:
			language = Language{kKotlinWords, "", "true false null", "//", NULL,
				"/*", "*/", "\"'",
				cLike | CAPITAL_TYPES | DECORATORS | TRIPLE_QUOTES};
			return true;
		case FILE_PYTHON:
			language = Language{kPythonWords, kPythonTypes, "True False None",
				"#", NULL, NULL, NULL, "\"'",
				cLike | DECORATORS | TRIPLE_QUOTES};
			return true;
		case FILE_RUBY:
			language = Language{kRubyWords, "", "true false nil", "#", NULL,
				"=begin", "=end", "\"'", cLike | CAPITAL_TYPES};
			return true;
		case FILE_LUA:
			language = Language{kLuaWords, "", "true false nil", "--", NULL,
				"--[[", "]]", "\"'", cLike};
			return true;
		case FILE_SQL:
			language = Language{kSqlWords, kSqlTypes, "true false null", "--",
				NULL, "/*", "*/", "\"'`",
				cLike | ANY_CASE | MULTILINE_STRINGS};
			return true;
		case FILE_PERL:
			language = Language{kPerlWords, "", "", "#", NULL, NULL, NULL,
				"\"'", cLike | DOLLARS | COMMENT_AFTER_BLANK};
			return true;
		case FILE_R:
			language = Language{kRWords, "", "TRUE FALSE NULL NA Inf", "#",
				NULL, NULL, NULL, "\"'", cLike};
			return true;
		case FILE_DART:
			language = Language{kDartWords, kDartTypes, "true false null", "//",
				NULL, "/*", "*/", "\"'",
				cLike | CAPITAL_TYPES | DECORATORS | TRIPLE_QUOTES};
			return true;
		case FILE_JULIA:
			language = Language{kJuliaWords, kJuliaTypes,
				"true false nothing missing pi Inf NaN", "#", NULL, "#=", "=#",
				"\"", cLike | DECORATORS | TRIPLE_QUOTES};
			return true;
		case FILE_FORTRAN:
			language = Language{kFortranWords, kFortranTypes, "true false", "!",
				NULL, NULL, NULL, "\"'", cLike | ANY_CASE};
			return true;
		case FILE_COBOL:
			language = Language{kCobolWords, kCobolTypes, kCobolConstants, "*>",
				NULL, NULL, NULL, "\"'", ANY_CASE | DASHED_WORDS};
			return true;
		case FILE_PASCAL:
			language = Language{kPascalWords, kPascalTypes, "true false nil",
				"//", NULL, "{", "}", "'", cLike | ANY_CASE, "(*", "*)"};
			return true;
		case FILE_ADA:
			language = Language{kAdaWords, kAdaTypes, "true false", "--", NULL,
				NULL, NULL, "\"", ANY_CASE};
			return true;
		case FILE_HASKELL:
			language = Language{kHaskellWords, kHaskellTypes,
				"True False Nothing", "--", NULL, "{-", "-}", "\"",
				CAPITAL_TYPES};
			return true;
		case FILE_LISP:
			language = Language{kLispWords, "", "t nil", ";", NULL, "#|", "|#",
				"\"", ANY_CASE | DASHED_WORDS};
			return true;
		case FILE_PROLOG:
			language = Language{kPrologWords, "", "true false fail", "%", NULL,
				"/*", "*/", "\"'", CALLS};
			return true;
		case FILE_SHELL:
		case FILE_RECIPE:
			language = Language{kShellWords, "", "true false", "#", NULL, NULL,
				NULL, "\"'`", DOLLARS | COMMENT_AFTER_BLANK | HERE_DOCUMENTS
					| MULTILINE_STRINGS | CALLS};
			return true;
		case FILE_MAKEFILE:
			language = Language{kMakeWords, "", "", "#", NULL, NULL, NULL,
				"\"'", DOLLARS | COMMENT_AFTER_BLANK};
			return true;
		case FILE_CMAKE:
			language = Language{kCMakeWords, "", kCMakeConstants, "#", NULL,
				"#[[", "]]", "\"",
				CALLS | DOLLARS | ANY_CASE | MULTILINE_STRINGS};
			return true;
		case FILE_DOCKERFILE:
			language = Language{kDockerWords, "", "", "#", NULL, NULL, NULL,
				"\"'", DOLLARS | ANY_CASE | LINE_COMMANDS
					| COMMENT_AFTER_BLANK};
			return true;
		case FILE_POWERSHELL:
			language = Language{kPowerShellWords, "", "", "#", NULL, "<#", "#>",
				"\"'", DOLLARS | ANY_CASE | MULTILINE_STRINGS};
			return true;
		case FILE_BATCH:
			language = Language{kBatchWords, "", "", "::", NULL, NULL, NULL,
				"\"", ANY_CASE | PERCENTS};
			return true;
		case FILE_RDEF:
			language = Language{kRdefWords, "", "true false", "//", NULL, "/*",
				"*/", "\"'", CALLS};
			return true;
		case FILE_JAM:
			language = Language{kJamWords, "", "", "#", NULL, NULL, NULL, "\"",
				DOLLARS | COMMENT_AFTER_BLANK | MULTILINE_STRINGS};
			return true;
		case FILE_YAB:
			language = Language{kYabWords, "", "true false", "//", NULL, NULL,
				NULL, "\"", CALLS | ANY_CASE | REM_COMMENTS};
			return true;
		case FILE_REZ:
			language = Language{kRezWords, "", "true false", "//", NULL, "/*",
				"*/", "\"'", CALLS | PREPROCESSOR};
			return true;
		case FILE_ASSEMBLY:
			language = Language{kAssemblyWords, "", "", ";", "//", "/*", "*/",
				"\"'", ANY_CASE | PREPROCESSOR};
			return true;
		case FILE_LEX_YACC:
			language = Language{kCWords, kCTypes, kCConstants, "//", NULL,
				"/*", "*/", "\"'", cLike | PREPROCESSOR};
			return true;
		case FILE_M4:
			language = Language{kM4Words, "", "", "#", "dnl", NULL, NULL, "\"",
				CALLS | DOLLARS | COMMENT_AFTER_BLANK};
			return true;
		case FILE_AWK:
			language = Language{kAwkWords, "", "", "#", NULL, NULL, NULL, "\"",
				CALLS | DOLLARS};
			return true;
		case FILE_TCL:
			language = Language{kTclWords, "", "", "#", NULL, NULL, NULL, "\"",
				DOLLARS | COMMENT_AFTER_BLANK | MULTILINE_STRINGS};
			return true;
		case FILE_PO:
			language = Language{kPoWords, "", "", "#", NULL, NULL, NULL, "\"",
				LINE_COMMANDS};
			return true;
		default:
			return false;
	}
}


std::set<std::string>
WordSet(const char* words)
{
	std::set<std::string> set;
	std::string word;
	for (const char* c = words;; c++) {
		if (*c == ' ' || *c == '\0') {
			if (!word.empty())
				set.insert(word);
			word.clear();
			if (*c == '\0')
				return set;
		} else
			word += *c;
	}
}


bool
IsCapitalized(const std::string& word)
{
	if (!isupper(static_cast<unsigned char>(word[0])))
		return false;
	for (size_t i = 1; i < word.size(); i++) {
		if (islower(static_cast<unsigned char>(word[i])))
			return true;
	}
	return false;
}


void
HighlightCode(Source& source, const Language& language, bool makefile)
{
	const std::set<std::string> keywords = WordSet(language.keywords);
	const std::set<std::string> types = WordSet(language.types);
	const std::set<std::string> constants = WordSet(language.constants);
	const unsigned flags = language.flags;
	// Words ending here-documents that start on the current line.
	std::vector<std::string> hereWords;

	size_t i = 0;
	while (i < source.length) {
		char c = source.text[i];

		if (c == '\n' && !hereWords.empty()) {
			size_t line = i + 1;
			for (size_t word = 0; word < hereWords.size(); word++) {
				while (line < source.length) {
					size_t end = source.LineEnd(line);
					size_t from = line;
					while (source.At(from) == '\t')
						from++;
					bool last = from <= end && std::string(source.text + from,
						end - from) == hereWords[word];
					source.Paint(line, end, SYNTAX_STRING);
					line = end + 1;
					if (last)
						break;
				}
			}
			hereWords.clear();
			i = line > source.length ? source.length : line - 1;
			if (i >= source.length || source.text[i] != '\n')
				continue;
			i++;
			continue;
		}

		// Makefile "target:" lines and "NAME =" assignments.
		if (makefile && (i == 0 || source.text[i - 1] == '\n')
			&& c != '\t' && c != '#' && c != ' ') {
			size_t end = source.LineEnd(i);
			size_t mark = i;
			while (mark < end && source.text[mark] != ':'
				&& source.text[mark] != '=' && source.text[mark] != '#') {
				mark++;
			}
			if (mark < end && source.text[mark] != '#') {
				bool target = source.text[mark] == ':'
					&& source.At(mark + 1) != '=';
				source.Paint(i, mark, target ? SYNTAX_TAG : SYNTAX_KEY);
				i = mark + 1;
				continue;
			}
		}

		// Block comments first: "--[[" and "#[[" also start line comments.
		if (language.blockStart != NULL && source.Has(i, language.blockStart)) {
			size_t end = source.Past(i + strlen(language.blockStart),
				language.blockEnd);
			source.Paint(i, end, SYNTAX_COMMENT);
			i = end;
			continue;
		}
		if (language.blockStart2 != NULL
			&& source.Has(i, language.blockStart2)) {
			size_t end = source.Past(i + strlen(language.blockStart2),
				language.blockEnd2);
			source.Paint(i, end, SYNTAX_COMMENT);
			i = end;
			continue;
		}

		bool comment = (language.lineComment != NULL
				&& source.Has(i, language.lineComment))
			|| (language.lineComment2 != NULL
				&& source.Has(i, language.lineComment2));
		if (comment && (flags & COMMENT_AFTER_BLANK) != 0
			&& !source.AfterBlank(i)) {
			comment = false;
		}
		if (comment) {
			size_t end = source.LineEnd(i);
			source.Paint(i, end, SYNTAX_COMMENT);
			i = end;
			continue;
		}

		if ((flags & PREPROCESSOR) != 0 && c == '#' && source.StartsLine(i)) {
			size_t word = source.SkipBlanks(i + 1);
			size_t end = word;
			while (IsWord(source.At(end)))
				end++;
			source.Paint(i, end, SYNTAX_DIRECTIVE);
			bool include = std::string(source.text + word, end - word)
				== "include";
			i = source.SkipBlanks(end);
			if (include && source.At(i) == '<') {
				size_t close = i;
				while (close < source.length && source.text[close] != '>'
					&& source.text[close] != '\n') {
					close++;
				}
				source.Paint(i, close + 1, SYNTAX_STRING);
				i = close + 1;
			}
			continue;
		}

		if ((flags & HERE_DOCUMENTS) != 0 && c == '<' && source.At(i + 1) == '<'
			&& source.At(i + 2) != '<') {
			size_t word = i + 2;
			if (source.At(word) == '-')
				word++;
			word = source.SkipBlanks(word);
			char quote = source.At(word);
			if (quote == '"' || quote == '\'' || quote == '\\')
				word++;
			size_t end = word;
			while (IsWord(source.At(end)))
				end++;
			if (end > word && IsWordStart(source.At(word))) {
				hereWords.push_back(std::string(source.text + word,
					end - word));
				if (quote == '"' || quote == '\'')
					end++;
				source.Paint(i + 2, end, SYNTAX_STRING);
				i = end;
				continue;
			}
			i += 2;
			continue;
		}

		if (strchr(language.quotes, c) != NULL && c != '\0') {
			// Rust: 'a is a lifetime, 'a' a character.
			if ((flags & LIFETIMES) != 0 && c == '\''
				&& source.At(i + 1) != '\\' && IsWord(source.At(i + 1))
				&& static_cast<unsigned char>(source.At(i + 1)) < 0x80
				&& source.At(i + 2) != '\'') {
				i++;
				continue;
			}
			size_t end;
			if ((flags & TRIPLE_QUOTES) != 0 && source.At(i + 1) == c
				&& source.At(i + 2) == c) {
				const char triple[4] = {c, c, c, '\0'};
				end = source.Past(i + 3, triple);
			} else {
				bool multiline = (flags & MULTILINE_STRINGS) != 0 || c == '`';
				// The shell takes everything between single quotes as it is.
				bool escapes = !((flags & HERE_DOCUMENTS) != 0 && c == '\'');
				end = StringEnd(source, i, multiline, escapes);
			}
			source.Paint(i, end, SYNTAX_STRING);
			// Variables are expanded inside double quotes.
			if ((flags & DOLLARS) != 0 && c == '"') {
				for (size_t k = i + 1; k + 1 < end;) {
					if (source.text[k] == '\\') {
						k += 2;
					} else if (source.text[k] == '$') {
						size_t past = VariableEnd(source, k);
						if (past > k + 1)
							source.Paint(k, past < end ? past : end,
								SYNTAX_VARIABLE);
						k = past;
					} else
						k++;
				}
			}
			i = end;
			continue;
		}

		if (c == '\\' && (flags & (DOLLARS | HERE_DOCUMENTS)) != 0) {
			i += 2;		// an escaped quote or "$" starts nothing
			continue;
		}

		if ((flags & DOLLARS) != 0 && c == '$') {
			size_t end = VariableEnd(source, i);
			if (end > i + 1)
				source.Paint(i, end, SYNTAX_VARIABLE);
			i = end;
			continue;
		}

		if ((flags & PERCENTS) != 0 && c == '%') {
			size_t end = i + 1;
			if (source.At(end) == '%')
				end++;
			if (IsDigit(source.At(end))) {
				end++;
			} else {
				while (IsWord(source.At(end)))
					end++;
				if (source.At(end) == '%')
					end++;
			}
			if (end > i + 1)
				source.Paint(i, end, SYNTAX_VARIABLE);
			i = end;
			continue;
		}

		// Batch labels, and comments started with "rem".
		if ((flags & PERCENTS) != 0 && c == ':' && source.StartsLine(i)) {
			size_t end = source.LineEnd(i);
			source.Paint(i, end, SYNTAX_TAG);
			i = end;
			continue;
		}

		if ((flags & DECORATORS) != 0 && c == '@' && IsWordStart(source.At(i + 1))) {
			size_t end = i + 1;
			while (IsWord(source.At(end)) || source.At(end) == '.')
				end++;
			source.Paint(i, end, SYNTAX_DIRECTIVE);
			i = end;
			continue;
		}

		if (IsDigit(c)) {
			size_t end = NumberEnd(source, i);
			source.Paint(i, end, SYNTAX_NUMBER);
			i = end;
			continue;
		}

		bool dashWord = c == '-' && makefile && source.Has(i, "-include");
		if (IsWordStart(c) || dashWord) {
			size_t end = i + 1;
			while (IsWord(source.At(end)))
				end++;
			// Shell and CMake names may hold dashes: apt-get is not "apt".
			if ((flags & (DOLLARS | HERE_DOCUMENTS | DASHED_WORDS)) != 0) {
				while (source.At(end) == '-' && IsWord(source.At(end + 1))) {
					for (end++; IsWord(source.At(end)); end++)
						;
				}
			}
			std::string word(source.text + i, end - i);
			if ((flags & ANY_CASE) != 0)
				word = Lower(word);

			if ((flags & (PERCENTS | REM_COMMENTS)) != 0 && word == "rem"
				&& source.StartsLine(i)) {
				size_t line = source.LineEnd(i);
				source.Paint(i, line, SYNTAX_COMMENT);
				i = line;
				continue;
			}

			SyntaxKind kind = SYNTAX_TEXT;
			bool keyword = keywords.count(word) > 0;
			if ((flags & LINE_COMMANDS) != 0 && !source.StartsLine(i))
				keyword = word == "as";
			if (keyword)
				kind = SYNTAX_KEYWORD;
			else if (types.count(word) > 0)
				kind = SYNTAX_TYPE;
			else if (constants.count(word) > 0)
				kind = SYNTAX_NUMBER;
			else if ((flags & CALLS) != 0
				&& source.At(source.SkipBlanks(end)) == '(')
				kind = SYNTAX_FUNCTION;
			else if ((flags & CAPITAL_TYPES) != 0 && IsCapitalized(word))
				kind = SYNTAX_TYPE;
			if (kind != SYNTAX_TEXT)
				source.Paint(i, end, kind);
			i = end;
			continue;
		}

		i++;
	}
}


// #pragma mark - data formats


void
HighlightJson(Source& source)
{
	size_t i = 0;
	while (i < source.length) {
		char c = source.text[i];
		if (source.Has(i, "//") || source.Has(i, "/*")) {
			size_t end = source.At(i + 1) == '/' ? source.LineEnd(i)
				: source.Past(i + 2, "*/");
			source.Paint(i, end, SYNTAX_COMMENT);
			i = end;
		} else if (c == '"') {
			size_t end = StringEnd(source, i, false);
			size_t next = end;
			while (next < source.length
				&& isspace(static_cast<unsigned char>(source.text[next]))) {
				next++;
			}
			source.Paint(i, end,
				source.At(next) == ':' ? SYNTAX_KEY : SYNTAX_STRING);
			// Blank space is passed only once.
			i = end;
		} else if (IsDigit(c) || (c == '-' && IsDigit(source.At(i + 1)))) {
			size_t end = NumberEnd(source, i);
			source.Paint(i, end, SYNTAX_NUMBER);
			i = end;
		} else if (IsWordStart(c)) {
			size_t end = i + 1;
			while (IsWord(source.At(end)))
				end++;
			std::string word(source.text + i, end - i);
			if (word == "true" || word == "false" || word == "null")
				source.Paint(i, end, SYNTAX_NUMBER);
			i = end;
		} else
			i++;
	}
}


bool
IsScalarConstant(const std::string& word)
{
	std::string lower = Lower(word);
	return lower == "true" || lower == "false" || lower == "null"
		|| lower == "yes" || lower == "no" || lower == "on" || lower == "off"
		|| lower == "~";
}


// A value in YAML, TOML or INI, from `i` to the end of the line.
void
PaintValue(Source& source, size_t i, size_t end, const char* comments)
{
	while (i < end) {
		char c = source.text[i];
		if (strchr(comments, c) != NULL && c != '\0' && source.AfterBlank(i)) {
			source.Paint(i, end, SYNTAX_COMMENT);
			return;
		}
		if (c == '"' || c == '\'') {
			size_t past = StringEnd(source, i, false, c == '"');
			source.Paint(i, past, SYNTAX_STRING);
			i = past;
		} else if (c == '&' || c == '*' || c == '$') {
			size_t past = c == '$' ? VariableEnd(source, i) : i + 1;
			while (c != '$' && past < end && (IsWord(source.text[past])
					|| source.text[past] == '-')) {
				past++;
			}
			if (past > i + 1)
				source.Paint(i, past, SYNTAX_VARIABLE);
			i = past;
		} else if (IsWord(c) || c == '-' || c == '+' || c == '~') {
			size_t past = i + 1;
			while (past < end && source.text[past] != ' '
				&& source.text[past] != '\t'
				&& strchr(",[]{}", source.text[past]) == NULL) {
				past++;
			}
			std::string word(source.text + i, past - i);
			size_t digit = word[0] == '-' || word[0] == '+' ? 1 : 0;
			if (IsScalarConstant(word) || (digit < word.size()
					&& IsDigit(word[digit]))) {
				source.Paint(i, past, SYNTAX_NUMBER);
			}
			// Inside {...} a word before ":" is a key.
			if (past > i + 1 && source.text[past - 1] == ':')
				source.Paint(i, past - 1, SYNTAX_KEY);
			i = past;
		} else
			i++;
	}
}


void
HighlightYaml(Source& source)
{
	// Lines indented further than this belong to a "|" or ">" block.
	long blockIndent = -1;

	for (size_t line = 0; line < source.length;) {
		size_t end = source.LineEnd(line);
		size_t i = source.SkipBlanks(line);
		long indent = static_cast<long>(i - line);

		if (blockIndent >= 0 && (i == end || indent > blockIndent)) {
			source.Paint(line, end, SYNTAX_STRING);
			line = end + 1;
			continue;
		}
		blockIndent = -1;

		if (source.Has(line, "---") || source.Has(line, "...")
			|| source.At(line) == '%') {
			source.Paint(line, end, SYNTAX_DIRECTIVE);
			line = end + 1;
			continue;
		}
		while (source.At(i) == '-' && (source.At(i + 1) == ' ' || i + 1 == end))
			i = source.SkipBlanks(i + 1);
		if (source.At(i) == '#') {
			source.Paint(i, end, SYNTAX_COMMENT);
			line = end + 1;
			continue;
		}

		// "key:" followed by a blank or nothing.
		size_t colon = i;
		if (source.At(i) == '"' || source.At(i) == '\'')
			colon = StringEnd(source, i, false);
		while (colon < end && !(source.text[colon] == ':'
				&& (colon + 1 >= end || isspace(
					static_cast<unsigned char>(source.text[colon + 1]))))) {
			if (source.text[colon] == '#' && source.AfterBlank(colon)) {
				colon = end;
				break;
			}
			colon++;
		}
		if (colon < end && strchr("{[", source.At(i)) == NULL) {
			source.Paint(i, colon, SYNTAX_KEY);
			i = source.SkipBlanks(colon + 1);
		}

		if (source.At(i) == '|' || source.At(i) == '>') {
			source.Paint(i, end, SYNTAX_DIRECTIVE);
			blockIndent = indent;
		} else
			PaintValue(source, i, end, "#");
		line = end + 1;
	}
}


// INI, properties, .env and TOML.
void
HighlightSettings(Source& source, bool toml)
{
	const char* comments = toml ? "#" : "#;";
	for (size_t line = 0; line < source.length;) {
		size_t end = source.LineEnd(line);
		size_t i = source.SkipBlanks(line);
		char c = source.At(i);

		if (c == '#' || (!toml && (c == ';' || c == '!'))) {
			source.Paint(i, end, SYNTAX_COMMENT);
		} else if (c == '[') {
			size_t close = i;
			while (close < end && source.text[close] != ']')
				close++;
			while (close < end && source.text[close] == ']')
				close++;
			source.Paint(i, close, SYNTAX_TAG);
			PaintValue(source, close, end, comments);
		} else {
			size_t equals = i;
			while (equals < end && source.text[equals] != '='
				&& (toml || source.text[equals] != ':')) {
				equals++;
			}
			if (equals < end) {
				source.Paint(i, equals, SYNTAX_KEY);
				i = source.SkipBlanks(equals + 1);
			}
			// TOML's strings may run over several lines.
			if (toml && (source.Has(i, "\"\"\"") || source.Has(i, "'''"))) {
				const char triple[4] = {source.At(i), source.At(i), source.At(i), 0};
				size_t past = source.Past(i + 3, triple);
				source.Paint(i, past, SYNTAX_STRING);
				end = source.LineEnd(past);
				PaintValue(source, past, end, comments);
			} else
				PaintValue(source, i, end, comments);
		}
		line = end + 1;
	}
}


void
HighlightCss(Source& source, size_t from, size_t to)
{
	int depth = 0;
	bool inValue = false;
	// Whether the statement being read is a selector, ending with "{".
	bool selector = true;
	bool decided = false;

	size_t i = from;
	while (i < to) {
		char c = source.text[i];
		if (source.Has(i, "/*")) {
			size_t end = source.Past(i + 2, "*/");
			source.Paint(i, end < to ? end : to, SYNTAX_COMMENT);
			i = end;
			continue;
		}
		if (source.Has(i, "//") && source.AfterBlank(i)) {
			size_t end = source.LineEnd(i);
			source.Paint(i, end < to ? end : to, SYNTAX_COMMENT);
			i = end;
			continue;
		}
		if (c == '{' || c == '}' || c == ';') {
			if (c == '{')
				depth++;
			else if (c == '}' && depth > 0)
				depth--;
			decided = false;
			inValue = false;
			i++;
			continue;
		}
		if (isspace(static_cast<unsigned char>(c))) {
			i++;
			continue;
		}
		if (!decided) {
			// Look once for what ends this statement.
			size_t end = i;
			while (end < to && source.text[end] != '{' && source.text[end] != ';'
				&& source.text[end] != '}') {
				if (source.text[end] == '"' || source.text[end] == '\'')
					end = StringEnd(source, end, false);
				else
					end++;
			}
			selector = (end < to && source.text[end] == '{') || depth == 0;
			decided = true;
		}

		if (c == '"' || c == '\'') {
			size_t end = StringEnd(source, i, false);
			source.Paint(i, end < to ? end : to, SYNTAX_STRING);
			i = end;
		} else if (c == '@') {
			size_t end = i + 1;
			while (IsWord(source.At(end)) || source.At(end) == '-')
				end++;
			source.Paint(i, end, SYNTAX_DIRECTIVE);
			i = end;
		} else if (c == '$') {
			size_t end = i + 1;
			while (IsWord(source.At(end)) || source.At(end) == '-')
				end++;
			source.Paint(i, end, SYNTAX_VARIABLE);
			i = end;
		} else if (!selector && (IsDigit(c) || (c == '.' && IsDigit(
				source.At(i + 1))) || (c == '#' && inValue))) {
			size_t end = i + 1;
			while (IsWord(source.At(end)) || source.At(end) == '%'
				|| source.At(end) == '.') {
				end++;
			}
			source.Paint(i, end, SYNTAX_NUMBER);
			i = end;
		} else if (IsWord(c) || c == '-') {
			size_t end = i + 1;
			while (IsWord(source.At(end)) || source.At(end) == '-')
				end++;
			if (selector)
				source.Paint(i, end, SYNTAX_TAG);
			else if (!inValue)
				source.Paint(i, end, SYNTAX_KEY);
			else if (source.At(end) == '(')
				source.Paint(i, end, SYNTAX_FUNCTION);
			i = end;
		} else {
			if (c == ':' && !selector)
				inValue = true;
			else if (selector && (c == '.' || c == '#' || c == '&' || c == '*'))
				source.Paint(i, i + 1, SYNTAX_TAG);
			i++;
		}
	}
}


bool
HasAnyCase(const Source& source, size_t i, const char* word)
{
	for (; *word != '\0'; word++, i++) {
		if (tolower(static_cast<unsigned char>(source.At(i))) != *word)
			return false;
	}
	return true;
}


void
HighlightMarkup(Source& source, bool html)
{
	size_t i = 0;
	while (i < source.length) {
		char c = source.text[i];
		if (source.Has(i, "<!--")) {
			size_t end = source.Past(i + 4, "-->");
			source.Paint(i, end, SYNTAX_COMMENT);
			i = end;
		} else if (source.Has(i, "<![CDATA[")) {
			size_t end = source.Past(i + 9, "]]>");
			source.Paint(i, end, SYNTAX_STRING);
			i = end;
		} else if (source.Has(i, "<?") || source.Has(i, "<!")) {
			size_t end = source.Past(i + 2, ">");
			source.Paint(i, end, SYNTAX_DIRECTIVE);
			i = end;
		} else if (c == '<' && (IsWordStart(source.At(i + 1))
				|| (source.At(i + 1) == '/' && IsWordStart(source.At(i + 2))))) {
			bool closing = source.At(i + 1) == '/';
			size_t name = i + (closing ? 2 : 1);
			size_t end = name;
			while (IsWord(source.At(end)) || source.At(end) == '-'
				|| source.At(end) == ':' || source.At(end) == '.') {
				end++;
			}
			source.Paint(i, end, SYNTAX_TAG);

			// Attributes, up to ">".
			size_t k = end;
			while (k < source.length && source.text[k] != '>'
				&& source.text[k] != '<') {
				char next = source.text[k];
				if (next == '"' || next == '\'') {
					size_t past = StringEnd(source, k, true, false);
					source.Paint(k, past, SYNTAX_STRING);
					k = past;
				} else if (next == '/' && source.At(k + 1) == '>') {
					source.Paint(k, k + 1, SYNTAX_TAG);
					k++;
				} else if (!isspace(static_cast<unsigned char>(next)) && next != '=') {
					size_t past = k + 1;
					while (past < source.length
						&& !isspace(static_cast<unsigned char>(source.text[past]))
						&& strchr("=/><\"'", source.text[past]) == NULL) {
						past++;
					}
					source.Paint(k, past, SYNTAX_KEY);
					k = past;
				} else
					k++;
			}
			if (source.At(k) == '>') {
				source.Paint(k, k + 1, SYNTAX_TAG);
				k++;
			}
			i = k;

			// Scripts and style sheets inside HTML are colored as such.
			bool script = html && !closing && HasAnyCase(source, name, "script")
				&& end - name == 6;
			bool style = html && !closing && HasAnyCase(source, name, "style")
				&& end - name == 5;
			if (!script && !style)
				continue;
			size_t stop = i;
			while (stop < source.length && !(source.text[stop] == '<'
					&& HasAnyCase(source, stop, script ? "</script" : "</style"))) {
				stop++;
			}
			if (style) {
				HighlightCss(source, i, stop);
			} else {
				std::vector<uint8_t> kinds(stop - i, SYNTAX_TEXT);
				Source inner = {source.text + i, stop - i, kinds};
				Language language;
				LanguageFor(FILE_JAVASCRIPT, language);
				HighlightCode(inner, language, false);
				for (size_t j = 0; j < kinds.size(); j++)
					source.kinds[i + j] = kinds[j];
			}
			i = stop;
		} else if (c == '&') {
			size_t end = i + 1;
			if (source.At(end) == '#')
				end++;
			while (isalnum(static_cast<unsigned char>(source.At(end))))
				end++;
			if (source.At(end) == ';')
				source.Paint(i, end + 1, SYNTAX_VARIABLE);
			i = end;
		} else
			i++;
	}
}


// The columns of a CSV file take turns in these colors.
const SyntaxKind kRainbow[] = {SYNTAX_KEYWORD, SYNTAX_STRING, SYNTAX_FUNCTION,
	SYNTAX_VARIABLE, SYNTAX_TYPE, SYNTAX_TAG, SYNTAX_NUMBER, SYNTAX_KEY};


// The first row names the columns; quoted text and numbers stand out. With
// `rainbow`, every column has a color of its own instead.
void
HighlightTable(Source& source, const char* separators, bool rainbow)
{
	const std::string ends = std::string(separators) + "\n\r";
	const size_t colors = sizeof(kRainbow) / sizeof(kRainbow[0]);
	bool header = true;
	size_t column = 0;
	size_t i = 0;
	while (i < source.length) {
		char c = source.text[i];
		bool atField = i == 0 || ends.find(source.text[i - 1]) != std::string::npos;
		if (c == '\n') {
			header = false;
			column = 0;
			i++;
		} else if (c == '"' && atField) {
			size_t end = i + 1;
			while (end < source.length) {
				if (source.text[end] == '"') {
					if (source.At(end + 1) != '"') {
						end++;
						break;
					}
					end++;
				}
				end++;
			}
			source.Paint(i, end, rainbow ? kRainbow[column % colors]
				: header ? SYNTAX_KEY : SYNTAX_STRING);
			i = end;
		} else if (c != '\0' && strchr(separators, c) != NULL) {
			source.Paint(i, i + 1, SYNTAX_COMMENT);
			column++;
			i++;
		} else {
			size_t end = i + 1;
			while (end < source.length
				&& ends.find(source.text[end]) == std::string::npos) {
				end++;
			}
			if (rainbow)
				source.Paint(i, end, kRainbow[column % colors]);
			else if (header)
				source.Paint(i, end, SYNTAX_KEY);
			else if (IsDigit(c) || ((c == '-' || c == '+' || c == '.')
					&& IsDigit(source.At(i + 1))))
				source.Paint(i, end, SYNTAX_NUMBER);
			i = end;
		}
	}
}


void
HighlightDiff(Source& source)
{
	for (size_t line = 0; line < source.length;) {
		size_t end = source.LineEnd(line);
		if (source.Has(line, "+++ ") || source.Has(line, "--- ")
			|| source.Has(line, "diff ") || source.Has(line, "index ")) {
			source.Paint(line, end, SYNTAX_KEYWORD);
		} else if (source.Has(line, "@@"))
			source.Paint(line, end, SYNTAX_DIRECTIVE);
		else if (source.At(line) == '+')
			source.Paint(line, end, SYNTAX_ADDED);
		else if (source.At(line) == '-')
			source.Paint(line, end, SYNTAX_REMOVED);
		line = end + 1;
	}
}


// Calendars, contacts and mail: "Name: value" lines. In mail, only up to the
// first empty line; quoted lines of the body count as comments.
void
HighlightRecords(Source& source, bool mail)
{
	bool header = true;
	for (size_t line = 0; line < source.length;) {
		size_t end = source.LineEnd(line);
		char c = source.At(line);
		if (mail && (end == line || (end == line + 1 && c == '\r')))
			header = false;

		if (!header) {
			if (c == '>')
				source.Paint(line, end, SYNTAX_COMMENT);
		} else if (source.Has(line, "BEGIN:") || source.Has(line, "END:")) {
			source.Paint(line, end, SYNTAX_TAG);
		} else if (c != ' ' && c != '\t') {
			// A line starting with a blank continues the one before.
			size_t name = line;
			while (name < end && source.text[name] != ':' && source.text[name] != ';'
				&& source.text[name] != ' ') {
				name++;
			}
			if (name < end && source.text[name] != ' ')
				source.Paint(line, name, SYNTAX_KEY);
		}
		line = end + 1;
	}
}


// Haiku's package descriptions: a name at the start of a line, then its value.
void
HighlightPackageInfo(Source& source)
{
	size_t i = 0;
	while (i < source.length) {
		char c = source.text[i];
		if (c == '#') {
			size_t end = source.LineEnd(i);
			source.Paint(i, end, SYNTAX_COMMENT);
			i = end;
		} else if (c == '"') {
			size_t end = StringEnd(source, i, true);
			source.Paint(i, end, SYNTAX_STRING);
			i = end;
		} else if ((i == 0 || source.text[i - 1] == '\n') && IsWordStart(c)) {
			size_t end = i + 1;
			while (IsWord(source.At(end)) || source.At(end) == '-')
				end++;
			source.Paint(i, end, SYNTAX_KEY);
			i = end;
		} else
			i++;
	}
}


// Commands, comments after "%" and the "@entries" of bibliographies.
void
HighlightTex(Source& source)
{
	size_t i = 0;
	while (i < source.length) {
		char c = source.text[i];
		if (c == '%') {
			size_t end = source.LineEnd(i);
			source.Paint(i, end, SYNTAX_COMMENT);
			i = end;
		} else if (c == '\\' || (c == '@' && source.StartsLine(i))) {
			size_t end = i + 1;
			while (isalpha(static_cast<unsigned char>(source.At(end))))
				end++;
			// "\%" and the like are single characters, not comments.
			if (end == i + 1)
				end++;
			source.Paint(i, end, c == '@' ? SYNTAX_DIRECTIVE : SYNTAX_KEYWORD);
			i = end;
		} else if (c == '$') {
			source.Paint(i, i + 1, SYNTAX_VARIABLE);
			i++;
		} else
			i++;
	}
}


// #pragma mark - colors


struct Palette {
	const char*	name;
	uint32_t	colors[SYNTAX_COUNT];
};


// Text, comment, keyword, type, string, number, function, variable,
// directive, tag, key, added, removed.
const Palette kPalettes[] = {
	{"light", {0, 0x5F6B5F, 0x0033B3, 0x00627A, 0x067D17, 0x1750EB, 0x7A4A00,
		0x871094, 0x8A5300, 0x800000, 0x6B2FA0, 0x067D17, 0xB3261E}},
	{"dark", {0, 0x7CA668, 0x6CB0EA, 0x4EC9B0, 0xCE9178, 0xB5CEA8, 0xDCDCAA,
		0x9CDCFE, 0xD39BCE, 0x6CB0EA, 0x9CDCFE, 0x8CC570, 0xF28B82}},
	{"sepia", {0, 0x6A5D47, 0x8A2E0B, 0x005560, 0x3A5A0F, 0x1A45C4, 0x734600,
		0x7E2D7A, 0x7C4307, 0x8B1E1E, 0x5B2391, 0x3A5A0F, 0x9B1C1C}},
	{"sepia-dark", {0, 0xA8967B, 0xE8A75A, 0x93C4A6, 0xBCC77E, 0xE29C8E,
		0xF0D58C, 0x9FC2D0, 0xD6A0C0, 0xEC9A66, 0xD9C08E, 0xA9C77A, 0xF29080}},
	{"dracula", {0, 0x939FD0, 0xFF79C6, 0x8BE9FD, 0xF1FA8C, 0xBD93F9, 0x50FA7B,
		0xFFB86C, 0xFF79C6, 0xFF79C6, 0x8BE9FD, 0x50FA7B, 0xFF8585}}
};

}	// namespace


bool
CanHighlight(FileType type)
{
	switch (type) {
		case FILE_JSON:
		case FILE_XML:
		case FILE_HTML:
		case FILE_CSS:
		case FILE_YAML:
		case FILE_INI:
		case FILE_TOML:
		case FILE_CSV:
		case FILE_DIFF:
		case FILE_CATKEYS:
		case FILE_PACKAGE_INFO:
		case FILE_TEX:
		case FILE_CALENDAR:
		case FILE_VCARD:
		case FILE_EMAIL:
			return true;
		default:
		{
			Language language;
			return LanguageFor(type, language);
		}
	}
}


char
TableSeparator(const char* text, size_t length)
{
	size_t tabs = 0;
	size_t commas = 0;
	size_t semicolons = 0;
	bool quoted = false;
	for (size_t i = 0; i < length && (quoted || text[i] != '\n'); i++) {
		if (text[i] == '"')
			quoted = !quoted;
		else if (!quoted && text[i] == '\t')
			tabs++;
		else if (!quoted && text[i] == ',')
			commas++;
		else if (!quoted && text[i] == ';')
			semicolons++;
	}
	if (tabs > commas && tabs > semicolons)
		return '\t';
	return semicolons > commas ? ';' : ',';
}


void
Highlight(FileType type, const char* text, size_t length,
	std::vector<uint8_t>& kinds)
{
	kinds.assign(length, SYNTAX_TEXT);
	Source source = {text, length, kinds};

	switch (type) {
		case FILE_JSON:
			HighlightJson(source);
			break;
		case FILE_XML:
		case FILE_HTML:
			HighlightMarkup(source, type == FILE_HTML);
			break;
		case FILE_CSS:
			HighlightCss(source, 0, length);
			break;
		case FILE_YAML:
			HighlightYaml(source);
			break;
		case FILE_INI:
		case FILE_TOML:
			HighlightSettings(source, type == FILE_TOML);
			break;
		case FILE_CSV:
		{
			const char separator[2] = {TableSeparator(text, length), '\0'};
			HighlightTable(source, separator, true);
			break;
		}
		case FILE_CATKEYS:
			HighlightTable(source, "\t", false);
			break;
		case FILE_PACKAGE_INFO:
			HighlightPackageInfo(source);
			break;
		case FILE_TEX:
			HighlightTex(source);
			break;
		case FILE_CALENDAR:
		case FILE_VCARD:
		case FILE_EMAIL:
			HighlightRecords(source, type == FILE_EMAIL);
			break;
		case FILE_DIFF:
			HighlightDiff(source);
			break;
		default:
		{
			Language language;
			if (LanguageFor(type, language))
				HighlightCode(source, language, type == FILE_MAKEFILE);
			break;
		}
	}

	// A color may only change between characters.
	for (size_t i = 1; i < length; i++) {
		if ((static_cast<unsigned char>(text[i]) & 0xC0) == 0x80)
			kinds[i] = kinds[i - 1];
	}
}


uint32_t
SyntaxColor(const char* palette, SyntaxKind kind)
{
	if (kind <= SYNTAX_TEXT || kind >= SYNTAX_COUNT)
		return 0;
	for (size_t i = 0; i < sizeof(kPalettes) / sizeof(kPalettes[0]); i++) {
		if (palette != NULL && strcmp(kPalettes[i].name, palette) == 0)
			return kPalettes[i].colors[kind];
	}
	return kPalettes[0].colors[kind];
}
