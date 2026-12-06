/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "Tidy.h"

#include <ctype.h>
#include <string.h>

#include "Highlight.h"


namespace tidy {

namespace {

const size_t kMaxProblems = 500;
const int kMaxDepth = 400;


size_t
LineOf(const std::string& text, size_t offset)
{
	size_t line = 1;
	for (size_t i = 0; i < offset && i < text.size(); i++) {
		if (text[i] == '\n')
			line++;
	}
	return line;
}


bool
IsSpace(char c)
{
	return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}


void
NewLine(std::string& out, int depth)
{
	out += '\n';
	out.append(static_cast<size_t>(depth), '\t');
}


// #pragma mark - JSON


// Past the digits at `i`.
size_t
DigitsEnd(const std::string& text, size_t i)
{
	while (i < text.size() && isdigit(static_cast<unsigned char>(text[i])))
		i++;
	return i;
}


bool
IsJsonNumber(const std::string& word)
{
	size_t i = !word.empty() && word[0] == '-' ? 1 : 0;
	size_t end = DigitsEnd(word, i);
	// No leading zeros.
	if (end == i || (word[i] == '0' && end > i + 1))
		return false;
	i = end;
	if (i < word.size() && word[i] == '.') {
		end = DigitsEnd(word, i + 1);
		if (end == i + 1)
			return false;
		i = end;
	}
	if (i < word.size() && (word[i] == 'e' || word[i] == 'E')) {
		i++;
		if (i < word.size() && (word[i] == '+' || word[i] == '-'))
			i++;
		end = DigitsEnd(word, i);
		if (end == i)
			return false;
		i = end;
	}
	return i == word.size();
}


// Copies tokens, replacing the white space between them. Comments (jsonc)
// are kept.
struct Json {
	const std::string&	text;
	size_t				at;
	std::string			out;
	// Comments read since the last token, still to be written.
	std::vector<std::string> comments;
	Layout				layout;

	void Break(int depth)
	{
		if (layout == LAYOUT_COMPACT)
			return;
		out += '\n';
		if (layout == LAYOUT_TABS)
			out.append(static_cast<size_t>(depth), '\t');
		else
			out.append(static_cast<size_t>(depth) * (layout == LAYOUT_TWO_SPACES ? 2 : 4), ' ');
	}

	void Skip()
	{
		while (at < text.size()) {
			if (IsSpace(text[at])) {
				at++;
			} else if (text.compare(at, 2, "//") == 0) {
				size_t end = text.find('\n', at);
				if (end == std::string::npos)
					end = text.size();
				size_t last = end;
				while (last > at && IsSpace(text[last - 1]))
					last--;
				comments.push_back(text.substr(at, last - at));
				at = end;
			} else if (text.compare(at, 2, "/*") == 0) {
				size_t end = text.find("*/", at + 2);
				if (end == std::string::npos)
					return;
				comments.push_back(text.substr(at, end + 2 - at));
				at = end + 2;
			} else
				return;
		}
	}

	// Writes waiting comments on lines of their own.
	bool Comments(int depth)
	{
		bool any = !comments.empty();
		for (size_t i = 0; i < comments.size(); i++) {
			if (!out.empty())
				Break(depth);
			out += comments[i];
			// Even when minified, a "//" comment has to end its line.
			if (layout == LAYOUT_COMPACT && comments[i].compare(0, 2, "//") == 0)
				out += '\n';
		}
		comments.clear();
		return any;
	}

	bool String()
	{
		size_t start = at;
		for (at++; at < text.size(); at++) {
			if (text[at] == '\\')
				at++;
			else if (text[at] == '\n')
				break;
			else if (text[at] == '"') {
				at++;
				out.append(text, start, at - start);
				return true;
			}
		}
		at = start;
		return false;
	}

	bool Word()
	{
		size_t start = at;
		while (at < text.size() && (isalnum(static_cast<unsigned char>(text[at]))
				|| strchr("+-.", text[at]) != NULL) && text[at] != '\0') {
			at++;
		}
		std::string word = text.substr(start, at - start);
		if (!IsJsonNumber(word) && word != "true" && word != "false" && word != "null") {
			at = start;
			return false;
		}
		out += word;
		return true;
	}

	bool Value(int depth)
	{
		if (at >= text.size() || depth > kMaxDepth)
			return false;
		char open = text[at];
		if (open == '"')
			return String();
		if (open != '{' && open != '[')
			return Word();

		char close = open == '{' ? '}' : ']';
		out += open;
		at++;
		bool empty = true;
		while (true) {
			Skip();
			if (at < text.size() && text[at] == close)
				break;
			Comments(depth + 1);
			Break(depth + 1);
			empty = false;
			if (open == '{') {
				if (at >= text.size() || text[at] != '"' || !String())
					return false;
				Skip();
				if (at >= text.size() || text[at] != ':')
					return false;
				at++;
				out += layout == LAYOUT_COMPACT ? ":" : ": ";
				Skip();
				if (Comments(depth + 1))
					Break(depth + 1);
			}
			if (!Value(depth + 1))
				return false;
			Skip();
			if (at >= text.size())
				return false;
			if (text[at] == ',') {
				out += ',';
				at++;
			} else if (text[at] != close)
				return false;
		}
		if (Comments(depth + 1))
			empty = false;
		if (!empty)
			Break(depth);
		out += close;
		at++;
		return true;
	}
};


bool
PrettifyJson(const std::string& text, std::string& result, size_t& errorLine,
	Layout layout)
{
	Json json = {text, 0, std::string(), std::vector<std::string>(), layout};
	if (text.compare(0, 3, "\xEF\xBB\xBF") == 0) {
		json.out = "\xEF\xBB\xBF";
		json.at = 3;
	}
	size_t start = json.out.size();
	json.Skip();
	if (json.Comments(0))
		json.Break(0);
	bool ok = json.Value(0);
	if (ok) {
		json.Skip();
		json.Comments(0);
		ok = json.at == text.size() && json.out.size() > start;
	}
	if (!ok) {
		errorLine = LineOf(text, json.at);
		return false;
	}
	result = json.out;
	if (result[result.size() - 1] != '\n')
		result += '\n';
	return true;
}


// #pragma mark - XML


struct Node {
	enum Kind { ELEMENT, TEXT, OTHER };

	Kind				kind;
	size_t				begin;		// the whole node in the source
	size_t				end;
	size_t				openEnd;	// elements: past the start tag
	size_t				closeBegin;	// elements: start of the end tag
	std::vector<Node>	children;
};


// Past the ">" that ends the tag starting at `i`, minding quoted values.
size_t
TagEnd(const std::string& text, size_t i)
{
	int brackets = 0;		// <!DOCTYPE x [ ... ]>
	for (i++; i < text.size(); i++) {
		char c = text[i];
		if (c == '"' || c == '\'') {
			i = text.find(c, i + 1);
			if (i == std::string::npos)
				break;
		} else if (c == '[')
			brackets++;
		else if (c == ']')
			brackets--;
		else if (c == '<' && brackets <= 0)
			break;
		else if (c == '>' && brackets <= 0)
			return i + 1;
	}
	return std::string::npos;
}


std::string
TagName(const std::string& text, size_t i)
{
	size_t end = i;
	while (end < text.size() && !IsSpace(text[end]) && text[end] != '>'
		&& text[end] != '/') {
		end++;
	}
	return text.substr(i, end - i);
}


// Reads nodes into `parent` until its end tag (named `name`) or, at the top,
// the end of the text.
bool
ReadNodes(const std::string& text, size_t& at, Node& parent,
	const std::string& name, int depth)
{
	if (depth > kMaxDepth)
		return false;
	while (at < text.size()) {
		Node node;
		node.begin = at;
		node.openEnd = node.closeBegin = 0;
		const char* closer = NULL;
		if (text.compare(at, 4, "<!--") == 0)
			closer = "-->";
		else if (text.compare(at, 9, "<![CDATA[") == 0)
			closer = "]]>";
		else if (text.compare(at, 2, "<?") == 0)
			closer = "?>";

		if (text.compare(at, 2, "</") == 0) {
			if (name.empty() || TagName(text, at + 2) != name)
				return false;
			parent.closeBegin = at;
			at = TagEnd(text, at);
			if (at == std::string::npos)
				return false;
			parent.end = at;
			return true;
		}

		if (closer != NULL) {
			size_t end = text.find(closer, at + 2);
			if (end == std::string::npos)
				return false;
			at = end + strlen(closer);
			// CDATA is text: keep what surrounds it as it is.
			node.kind = closer[0] == ']' ? Node::TEXT : Node::OTHER;
		} else if (text.compare(at, 2, "<!") == 0) {
			at = TagEnd(text, at);
			if (at == std::string::npos)
				return false;
			node.kind = Node::OTHER;
		} else if (text[at] == '<') {
			size_t end = TagEnd(text, at);
			std::string child = TagName(text, at + 1);
			if (end == std::string::npos || child.empty())
				return false;
			node.kind = Node::ELEMENT;
			node.openEnd = end;
			at = end;
			if (text[end - 2] != '/'
				&& !ReadNodes(text, at, node, child, depth + 1)) {
				return false;
			}
		} else {
			size_t end = text.find('<', at);
			if (end == std::string::npos)
				end = text.size();
			at = end;
			bool blank = true;
			for (size_t i = node.begin; i < end; i++)
				blank = blank && IsSpace(text[i]);
			if (blank)
				continue;
			node.kind = Node::TEXT;
		}
		node.end = at;
		parent.children.push_back(node);
	}
	return name.empty();
}


void
WriteNode(const std::string& text, const Node& node, int depth,
	std::string& out)
{
	if (!out.empty())
		NewLine(out, depth);
	bool mixed = false;
	for (size_t i = 0; i < node.children.size(); i++)
		mixed = mixed || node.children[i].kind == Node::TEXT;

	// Text content, and elements that keep their space, stay as written.
	if (node.kind != Node::ELEMENT || node.closeBegin == 0 || mixed
		|| text.substr(node.begin, node.openEnd - node.begin)
			.find("xml:space") != std::string::npos) {
		out.append(text, node.begin, node.end - node.begin);
		return;
	}

	out.append(text, node.begin, node.openEnd - node.begin);
	for (size_t i = 0; i < node.children.size(); i++)
		WriteNode(text, node.children[i], depth + 1, out);
	// "<a> </a>" may mean a space: leave empty elements as they are.
	if (node.children.empty())
		out.append(text, node.openEnd, node.closeBegin - node.openEnd);
	else
		NewLine(out, depth);
	out.append(text, node.closeBegin, node.end - node.closeBegin);
}


bool
PrettifyXml(const std::string& text, std::string& result, size_t& errorLine)
{
	size_t at = text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0;
	std::string prefix = text.substr(0, at);
	Node root;
	root.kind = Node::ELEMENT;
	if (!ReadNodes(text, at, root, "", 0)) {
		errorLine = LineOf(text, at < text.size() ? at : text.size() - 1);
		return false;
	}
	std::string out;
	bool element = false;
	for (size_t i = 0; i < root.children.size(); i++) {
		if (root.children[i].kind == Node::TEXT) {
			errorLine = LineOf(text, root.children[i].begin);
			return false;
		}
		element = element || root.children[i].kind == Node::ELEMENT;
		WriteNode(text, root.children[i], 0, out);
	}
	if (!element) {
		errorLine = 1;
		return false;
	}
	result = prefix + out + "\n";
	return true;
}


// #pragma mark - indentation


struct Line {
	size_t	begin;
	size_t	text;		// the first character that is not a blank
	size_t	end;		// the newline or the end
	bool	inString;	// continues a multi-line string
};


std::vector<Line>
Lines(FileType type, const std::string& text)
{
	std::vector<uint8_t> kinds;
	// YAML's block text may be re-indented along with the rest.
	if (type != FILE_YAML)
		Highlight(type, text.data(), text.size(), kinds);

	std::vector<Line> lines;
	for (size_t begin = 0; begin < text.size();) {
		Line line;
		line.begin = begin;
		line.text = begin;
		while (line.text < text.size()
			&& (text[line.text] == ' ' || text[line.text] == '\t')) {
			line.text++;
		}
		line.end = text.find('\n', begin);
		if (line.end == std::string::npos)
			line.end = text.size();
		line.inString = !kinds.empty() && begin > 0
			&& kinds[begin] == SYNTAX_STRING
			&& (kinds[begin - 1] == SYNTAX_STRING
				|| line.text > begin);
		lines.push_back(line);
		begin = line.end + 1;
	}
	return lines;
}


bool
IsBlank(const std::string& text, const Line& line)
{
	return line.text >= line.end || text[line.text] == '\r';
}


// The number of spaces one level of indentation takes in this file.
size_t
IndentUnit(const std::string& text, const std::vector<Line>& lines,
	size_t fallback)
{
	size_t unit = 0;
	for (size_t i = 0; i < lines.size(); i++) {
		const Line& line = lines[i];
		size_t width = line.text - line.begin;
		if (line.inString || IsBlank(text, line) || width < 2
			|| text.find('\t', line.begin) < line.text
			|| text[line.text] == '*') {		// comment continuation
			continue;
		}
		if (unit == 0 || width < unit)
			unit = width;
	}
	return unit == 0 || unit > 8 ? fallback : unit;
}


size_t
Columns(const std::string& text, const Line& line, size_t unit)
{
	size_t columns = 0;
	for (size_t i = line.begin; i < line.text; i++)
		columns = text[i] == '\t' ? (columns / unit + 1) * unit : columns + 1;
	return columns;
}


std::string
Reindent(FileType type, const std::string& text, bool tabs)
{
	std::vector<Line> lines = Lines(type, text);
	size_t fallback = type == FILE_YAML ? 2 : 4;
	size_t unit = IndentUnit(text, lines, fallback);

	std::string out;
	size_t copied = 0;
	for (size_t i = 0; i < lines.size(); i++) {
		const Line& line = lines[i];
		if (line.inString || line.text == line.begin)
			continue;
		size_t columns = Columns(text, line, unit);
		out.append(text, copied, line.begin - copied);
		if (tabs) {
			out.append(columns / unit, '\t');
			out.append(columns % unit, ' ');
		} else
			out.append(columns, ' ');
		copied = line.text;
	}
	out.append(text, copied, std::string::npos);
	return out;
}


void
Add(std::vector<Problem>& problems, const Line& line, ProblemKind kind)
{
	if (problems.size() >= kMaxProblems)
		return;
	Problem problem = {line.begin, line.text, kind};
	problems.push_back(problem);
}


void
CheckYaml(const std::string& text, std::vector<Problem>& problems)
{
	std::vector<Line> lines = Lines(FILE_YAML, text);
	long blockIndent = -1;		// of the line that opened a "|" or ">" block
	for (size_t i = 0; i < lines.size(); i++) {
		const Line& line = lines[i];
		if (IsBlank(text, line))
			continue;
		size_t spaces = 0;
		while (line.begin + spaces < line.text
			&& text[line.begin + spaces] == ' ') {
			spaces++;
		}
		if (blockIndent >= 0) {
			// Past the block's spaces, tabs are part of its text.
			if (static_cast<long>(spaces) > blockIndent)
				continue;
			blockIndent = -1;
		}
		if (text[line.text] == '#')
			continue;
		if (line.begin + spaces < line.text) {
			Add(problems, line, TAB_IN_YAML);
			continue;
		}
		size_t end = line.end;
		size_t comment = text.find(" #", line.text);
		if (comment < end)
			end = comment;
		while (end > line.text && IsSpace(text[end - 1]))
			end--;
		while (end > line.text && (text[end - 1] == '-' || text[end - 1] == '+'
				|| isdigit(static_cast<unsigned char>(text[end - 1])))) {
			end--;
		}
		if (end > line.text + 1 && (text[end - 1] == '|' || text[end - 1] == '>')
			&& text[end - 2] == ' ') {
			blockIndent = static_cast<long>(spaces);
		}
	}
}


void
CheckMakefile(const std::string& text, std::vector<Problem>& problems)
{
	std::vector<Line> lines = Lines(FILE_MAKEFILE, text);
	bool inRule = false;
	bool continued = false;
	for (size_t i = 0; i < lines.size(); i++) {
		const Line& line = lines[i];
		bool wasContinued = continued;
		size_t last = line.end;
		while (last > line.begin && text[last - 1] == '\r')
			last--;
		continued = last > line.begin && text[last - 1] == '\\';
		if (wasContinued || IsBlank(text, line) || text[line.text] == '#')
			continue;

		std::string body = text.substr(line.text, last - line.text);
		std::string first = body.substr(0, body.find_first_of(" \t("));
		bool directive = first == "ifeq" || first == "ifneq" || first == "ifdef"
			|| first == "ifndef" || first == "else" || first == "endif"
			|| first == "include" || first == "-include" || first == "define"
			|| first == "endef" || first == "export";
		if (directive)
			continue;

		if (line.text > line.begin) {
			if (inRule && text[line.begin] == ' ')
				Add(problems, line, SPACES_IN_RECIPE);
			continue;
		}
		// An unindented line: a rule starts with "target:" (not ":=").
		size_t colon = body.find(':');
		size_t equals = body.find('=');
		inRule = colon != std::string::npos
			&& (equals == std::string::npos || colon + 1 < equals);
	}
}


void
CheckPython(const std::string& text, std::vector<Problem>& problems)
{
	std::vector<uint8_t> kinds;
	Highlight(FILE_PYTHON, text.data(), text.size(), kinds);
	std::vector<Line> lines = Lines(FILE_PYTHON, text);

	// The file's habit is what most indented lines begin with.
	size_t tabbed = 0;
	size_t spaced = 0;
	std::vector<bool> counts(lines.size(), false);
	int depth = 0;
	bool continued = false;
	for (size_t i = 0; i < lines.size(); i++) {
		const Line& line = lines[i];
		// Inside brackets, strings and after "\" indentation is free.
		counts[i] = depth == 0 && !continued && !line.inString
			&& line.text > line.begin && !IsBlank(text, line)
			&& text[line.text] != '#';
		if (counts[i])
			(text[line.begin] == '\t' ? tabbed : spaced)++;
		for (size_t k = line.begin; k < line.end; k++) {
			if (kinds[k] == SYNTAX_STRING || kinds[k] == SYNTAX_COMMENT)
				continue;
			if (strchr("([{", text[k]) != NULL && text[k] != '\0')
				depth++;
			else if (strchr(")]}", text[k]) != NULL && text[k] != '\0'
				&& depth > 0)
				depth--;
		}
		continued = line.end > line.begin && text[line.end - 1] == '\\';
	}

	char usual = tabbed > spaced ? '\t' : ' ';
	for (size_t i = 0; i < lines.size(); i++) {
		if (!counts[i])
			continue;
		const Line& line = lines[i];
		for (size_t k = line.begin; k < line.text; k++) {
			if (text[k] != usual) {
				Add(problems, line, MIXED_INDENTATION);
				break;
			}
		}
	}
}


}	// namespace


bool
CanPrettify(FileType type)
{
	return type == FILE_JSON || type == FILE_XML;
}


// Whether white space at the start of a line is part of what the file says.
static bool
IndentationIsContent(FileType type)
{
	return type == FILE_CSV || type == FILE_DIFF || type == FILE_CATKEYS
		|| type == FILE_CALENDAR || type == FILE_VCARD || type == FILE_EMAIL;
}


bool
CanIndentWithTabs(FileType type)
{
	return type != FILE_YAML && !IndentationIsContent(type);
}


bool
CanIndentWithSpaces(FileType type)
{
	return type != FILE_MAKEFILE && !IndentationIsContent(type);
}


bool
Prettify(FileType type, const std::string& text, std::string& result,
	size_t& errorLine, Layout layout)
{
	errorLine = 1;
	if (text.empty() || !CanPrettify(type)
		|| text.find('\0') != std::string::npos) {
		return false;
	}
	// Work with "\n" and give the file back its own line ends.
	bool windows = text.find("\r\n") != std::string::npos;
	std::string plain;
	for (size_t i = 0; i < text.size(); i++) {
		if (!(text[i] == '\r' && i + 1 < text.size() && text[i + 1] == '\n'))
			plain += text[i];
	}
	std::string out;
	bool ok = type == FILE_JSON ? PrettifyJson(plain, out, errorLine, layout)
		: PrettifyXml(plain, out, errorLine);
	if (!ok)
		return false;
	if (!windows) {
		result = out;
		return true;
	}
	result.clear();
	for (size_t i = 0; i < out.size(); i++) {
		if (out[i] == '\n')
			result += '\r';
		result += out[i];
	}
	return true;
}


std::string
IndentWithTabs(FileType type, const std::string& text)
{
	if (!CanIndentWithTabs(type))
		return text;
	// Elsewhere in a Makefile a tab would make a line into a command.
	if (type == FILE_MAKEFILE)
		return FixProblems(type, text);
	return Reindent(type, text, true);
}


std::string
IndentWithSpaces(FileType type, const std::string& text)
{
	return CanIndentWithSpaces(type) ? Reindent(type, text, false) : text;
}


bool
ChecksIndentation(FileType type)
{
	return type == FILE_YAML || type == FILE_MAKEFILE || type == FILE_PYTHON;
}


std::vector<Problem>
FindProblems(FileType type, const std::string& text)
{
	std::vector<Problem> problems;
	if (type == FILE_YAML)
		CheckYaml(text, problems);
	else if (type == FILE_MAKEFILE)
		CheckMakefile(text, problems);
	else if (type == FILE_PYTHON)
		CheckPython(text, problems);
	return problems;
}


std::string
FixProblems(FileType type, const std::string& text)
{
	std::string current = text;
	// FindProblems() reports a limited number at a time.
	for (int round = 0; round < 1000; round++) {
		std::vector<Problem> problems = FindProblems(type, current);
		if (problems.empty())
			break;
		std::vector<Line> lines = Lines(type, current);
		size_t unit = IndentUnit(current, lines, type == FILE_YAML ? 2 : 4);
		// Python: towards what most lines use.
		bool tabs = type == FILE_MAKEFILE;
		if (type == FILE_PYTHON) {
			size_t tabbed = 0;
			size_t spaced = 0;
			for (size_t i = 0; i < lines.size(); i++) {
				if (lines[i].text > lines[i].begin && !lines[i].inString)
					(current[lines[i].begin] == '\t' ? tabbed : spaced)++;
			}
			tabs = tabbed > spaced;
		}

		std::string out;
		size_t copied = 0;
		for (size_t i = 0; i < problems.size(); i++) {
			Line line = {problems[i].begin, problems[i].end, 0, false};
			size_t columns = Columns(current, line, unit);
			out.append(current, copied, line.begin - copied);
			if (type == FILE_MAKEFILE)
				out += '\t';
			else if (tabs) {
				out.append(columns / unit, '\t');
				out.append(columns % unit, ' ');
			} else
				out.append(columns, ' ');
			copied = line.text;
		}
		out.append(current, copied, std::string::npos);
		if (out == current)
			break;
		current = out;
	}
	return current;
}


// #pragma mark - tables


namespace {

struct Row {
	std::vector<std::string>	fields;
	bool						crlf;
};


// Rows and fields, split at what is outside quotes. `finalLine` tells whether
// the last row ended with a line end.
std::vector<Row>
SplitTable(const std::string& text, char separator, bool& finalLine)
{
	std::vector<Row> rows;
	Row row;
	row.crlf = false;
	std::string field;
	bool quoted = false;
	finalLine = false;
	for (size_t i = 0; i < text.size(); i++) {
		char c = text[i];
		finalLine = false;
		if (c == '"')
			quoted = !quoted;
		if (!quoted && c == separator) {
			row.fields.push_back(field);
			field.clear();
		} else if (!quoted && c == '\n') {
			if (!field.empty() && field[field.size() - 1] == '\r') {
				field.erase(field.size() - 1);
				row.crlf = true;
			}
			row.fields.push_back(field);
			rows.push_back(row);
			row.fields.clear();
			row.crlf = false;
			field.clear();
			finalLine = true;
		} else
			field += c;
	}
	if (!finalLine && (!field.empty() || !row.fields.empty())) {
		row.fields.push_back(field);
		rows.push_back(row);
	}
	return rows;
}


std::string
Trimmed(const std::string& field)
{
	size_t begin = field.find_first_not_of(' ');
	if (begin == std::string::npos)
		return std::string();
	return field.substr(begin, field.find_last_not_of(' ') + 1 - begin);
}


// Characters rather than bytes.
size_t
Width(const std::string& text)
{
	size_t width = 0;
	for (size_t i = 0; i < text.size(); i++) {
		if ((static_cast<unsigned char>(text[i]) & 0xC0) != 0x80)
			width++;
	}
	return width;
}


bool
IsNumber(const std::string& text)
{
	size_t i = text.find_first_of("+-") == 0 ? 1 : 0;
	size_t digits = 0;
	for (; i < text.size() && (isdigit(static_cast<unsigned char>(text[i]))
			|| text[i] == '.'); i++) {
		if (text[i] != '.')
			digits++;
	}
	if (digits > 0 && i < text.size() && (text[i] == 'e' || text[i] == 'E')) {
		i++;
		if (i < text.size() && (text[i] == '+' || text[i] == '-'))
			i++;
		digits = 0;
		for (; i < text.size() && isdigit(static_cast<unsigned char>(text[i])); i++)
			digits++;
	}
	return digits > 0 && i == text.size();
}


std::string
JoinTable(const std::vector<Row>& rows, char separator, bool finalLine)
{
	std::string out;
	for (size_t r = 0; r < rows.size(); r++) {
		for (size_t f = 0; f < rows[r].fields.size(); f++) {
			if (f > 0)
				out += separator;
			out += rows[r].fields[f];
		}
		if (r + 1 < rows.size() || finalLine)
			out += rows[r].crlf ? "\r\n" : "\n";
	}
	return out;
}


}	// namespace


bool
CanAlignColumns(FileType type)
{
	return type == FILE_CSV;
}


std::string
CompactColumns(FileType type, const std::string& text)
{
	if (!CanAlignColumns(type))
		return text;
	char separator = TableSeparator(text.data(), text.size());
	bool finalLine;
	std::vector<Row> rows = SplitTable(text, separator, finalLine);
	for (size_t r = 0; r < rows.size(); r++) {
		for (size_t f = 0; f < rows[r].fields.size(); f++)
			rows[r].fields[f] = Trimmed(rows[r].fields[f]);
	}
	return JoinTable(rows, separator, finalLine);
}


std::string
AlignColumns(FileType type, const std::string& text)
{
	if (!CanAlignColumns(type))
		return text;
	char separator = TableSeparator(text.data(), text.size());
	bool finalLine;
	std::vector<Row> rows = SplitTable(text, separator, finalLine);

	// How wide each column is, and whether all below its name are numbers.
	std::vector<size_t> widths;
	std::vector<int> numbers;		// 0 no values yet, 1 numbers, -1 not
	for (size_t r = 0; r < rows.size(); r++) {
		std::vector<std::string>& fields = rows[r].fields;
		for (size_t f = 0; f < fields.size(); f++) {
			fields[f] = Trimmed(fields[f]);
			if (f >= widths.size()) {
				widths.push_back(0);
				numbers.push_back(0);
			}
			if (fields.size() == 1 && fields[f].empty())
				continue;
			if (Width(fields[f]) > widths[f])
				widths[f] = Width(fields[f]);
			if (r > 0 && !fields[f].empty() && numbers[f] >= 0)
				numbers[f] = IsNumber(fields[f]) ? 1 : -1;
		}
	}

	for (size_t r = 0; r < rows.size(); r++) {
		std::vector<std::string>& fields = rows[r].fields;
		for (size_t f = 0; f < fields.size(); f++) {
			size_t pad = widths[f] - Width(fields[f]);
			if (fields.size() == 1 && fields[f].empty())
				pad = 0;
			if (numbers[f] > 0)
				fields[f].insert(0, pad, ' ');
			else if (f + 1 < fields.size())
				fields[f].append(pad, ' ');
		}
	}
	return JoinTable(rows, separator, finalLine);
}


}	// namespace tidy
