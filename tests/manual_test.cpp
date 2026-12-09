/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include <dirent.h>
#include <stdio.h>
#include <string.h>

#include <set>
#include <string>
#include <vector>

#include "../src/HelpTopics.h"
#include "../src/Manual.h"


static int sFailures = 0;


static void
Check(bool ok, const char* what, const std::string& detail = "")
{
	if (!ok) {
		printf("FAILED: %s %s\n", what, detail.c_str());
		sFailures++;
	}
}


static bool
Has(const std::string& text, const char* part)
{
	return text.find(part) != std::string::npos;
}


static std::set<std::string>
List(const char* folder)
{
	std::set<std::string> names;
	DIR* directory = opendir(folder);
	if (directory == NULL)
		return names;
	for (const dirent* entry = readdir(directory); entry != NULL;
			entry = readdir(directory)) {
		if (entry->d_name[0] != '.')
			names.insert(entry->d_name);
	}
	closedir(directory);
	return names;
}


static std::string
Read(const std::string& path)
{
	std::string contents;
	FILE* file = fopen(path.c_str(), "rb");
	if (file == NULL)
		return contents;
	char buffer[4096];
	size_t length = fread(buffer, 1, sizeof(buffer), file);
	while (length > 0) {
		contents.append(buffer, length);
		length = fread(buffer, 1, sizeof(buffer), file);
	}
	fclose(file);
	return contents;
}


// The manual as shipped: complete, and pointing only at things that exist.
static void
TheManual()
{
	manual::Files sources;
	std::set<std::string> names = List("../help/src");
	for (std::set<std::string>::const_iterator name = names.begin(); name != names.end();
			++name) {
		sources[*name] = Read("../help/src/" + *name);
	}
	std::set<std::string> pictures = List("../help/images");
	pictures.insert("inkwell.png");

	std::vector<std::string> problems;
	manual::Files files = manual::Build(sources, pictures, problems);
	for (size_t i = 0; i < problems.size(); i++)
		Check(false, "manual:", problems[i]);

	for (int i = 0; i < FILE_TYPE_COUNT; i++) {
		FileType type = static_cast<FileType>(i);
		Check(files.count(help::TypePage(type)) == 1, "type page", help::TypePage(type));
		Check(files.count(std::string("icons/") + help::TypeSlug(type) + ".svg") == 1,
			"icon", help::TypeSlug(type));
	}
	Check(Has(files["index.html"], "search.js"), "search on the index");
	Check(Has(files["index.html"], "type-json.html"), "types on the index");
	Check(Has(files["search-index.js"], "\"page\":\"markdown.html\""), "search index");
	Check(Has(files["type-json.html"], "<tr><th>Prettify</th><td>yes</td></tr>"),
		"facts from the code");
	Check(Has(files["type-json.html"], "<code>*.json</code>"), "names from the code");
	Check(Has(files["type-pdf.html"], "read-only"), "binary types");
	Check(Has(files["type-yaml.html"], "<tr><th>Indentation warnings</th><td>yes</td></tr>"),
		"indentation warnings");
	Check(Has(files["type-rtf.html"], "<tr><th>Syntax colors</th><td>no</td></tr>"),
		"rich text has no layout commands");
	Check(Has(files["type-markdown.html"], "<tr><th>Reading mode</th><td>yes</td></tr>"),
		"Markdown is read");
	Check(Has(files["type-rtf.html"], "<tr><th>Reading mode</th><td>yes</td></tr>"),
		"rich text is read");
	Check(Has(files["type-json.html"], "<tr><th>Reading mode</th><td>no</td></tr>"),
		"code is not read");

	// Every sample a page names is really there.
	const std::string& types = sources["file-types.md"];
	for (size_t at = types.find("`samples/"); at != std::string::npos;
			at = types.find("`samples/", at + 1)) {
		std::string path = types.substr(at + 1, types.find('`', at + 1) - at - 1);
		Check(!Read("../" + path).empty(), "sample", path);
	}
}


static bool
Reports(const manual::Files& sources, const char* problem)
{
	std::vector<std::string> problems;
	manual::Build(sources, std::set<std::string>(), problems);
	for (size_t i = 0; i < problems.size(); i++) {
		if (Has(problems[i], problem))
			return true;
	}
	return false;
}


static void
Problems()
{
	manual::Files sources;
	Check(Reports(sources, "missing style.css"), "missing style");
	Check(Reports(sources, "index.md"), "missing page");
	Check(Reports(sources, "for json"), "missing type section");

	sources["index.md"] = "# A <title> & \"quotes\"\n\n[gone](nowhere.html) "
		"![](images/missing.png) [web](https://example.com) [here](#top)\n";
	sources["style.css"] = "";
	sources["search.js"] = "";
	sources["file-types.md"] = "## json\n\n**Not supported:** nothing.\n";
	Check(Reports(sources, "nothing at nowhere.html"), "dead link");
	Check(Reports(sources, "nothing at images/missing.png"), "missing picture");
	Check(Reports(sources, "without a description"), "picture without text");
	Check(!Reports(sources, "example.com"), "web links are not checked");
	Check(!Reports(sources, "for json"), "section found");

	std::vector<std::string> problems;
	manual::Files files = manual::Build(sources, std::set<std::string>(), problems);
	Check(Has(files["index.html"], "<title>A &lt;title&gt; &amp; &quot;quotes&quot;"),
		"escaped title");
}


static void
Topics()
{
	std::set<std::string> slugs;
	for (int i = 0; i < FILE_TYPE_COUNT; i++)
		slugs.insert(help::TypeSlug(static_cast<FileType>(i)));
	Check(slugs.size() == FILE_TYPE_COUNT, "each type has its own page");
	Check(strcmp(help::TypeTitle(FILE_JSON), "JSON") == 0, "title");
	Check(help::TypePage(FILE_PACKAGE_INFO) == "type-packageinfo.html", "page name");
	Check(help::TypePage(FILE_TYPE_COUNT) == "type-other.html", "unknown type");
}


int
main()
{
	TheManual();
	Problems();
	Topics();
	if (sFailures > 0) {
		printf("%d manual tests failed\n", sFailures);
		return 1;
	}
	printf("All manual tests passed.\n");
	return 0;
}
