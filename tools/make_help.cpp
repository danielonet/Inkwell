/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


// Writes the user manual:  make_help <help folder> <app icon> <output folder>

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <sys/stat.h>

#include <set>
#include <string>
#include <vector>

#include "Manual.h"


static bool
Read(const std::string& path, std::string& contents)
{
	FILE* file = fopen(path.c_str(), "rb");
	if (file == NULL)
		return false;
	contents.clear();
	char buffer[65536];
	size_t length = fread(buffer, 1, sizeof(buffer), file);
	while (length > 0) {
		contents.append(buffer, length);
		length = fread(buffer, 1, sizeof(buffer), file);
	}
	bool ok = ferror(file) == 0;
	fclose(file);
	return ok;
}


static bool
Write(const std::string& path, const std::string& contents)
{
	FILE* file = fopen(path.c_str(), "wb");
	if (file == NULL)
		return false;
	bool ok = fwrite(contents.data(), 1, contents.size(), file) == contents.size();
	return fclose(file) == 0 && ok;
}


static bool
MakeFolder(const std::string& path)
{
	return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
}


static std::set<std::string>
List(const std::string& folder)
{
	std::set<std::string> names;
	DIR* directory = opendir(folder.c_str());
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


int
main(int argc, char** argv)
{
	if (argc != 4) {
		fprintf(stderr, "usage: %s <help folder> <app icon> <output folder>\n", argv[0]);
		return 2;
	}
	const std::string root = argv[1];
	const std::string output = argv[3];

	manual::Files sources;
	std::set<std::string> names = List(root + "/src");
	for (std::set<std::string>::const_iterator name = names.begin(); name != names.end();
			++name) {
		if (!Read(root + "/src/" + *name, sources[*name])) {
			fprintf(stderr, "cannot read %s\n", name->c_str());
			return 1;
		}
	}

	std::set<std::string> pictures = List(root + "/images");
	pictures.insert("inkwell.png");

	std::vector<std::string> problems;
	manual::Files files = manual::Build(sources, pictures, problems);
	for (size_t i = 0; i < problems.size(); i++)
		fprintf(stderr, "%s\n", problems[i].c_str());
	if (!problems.empty())
		return 1;

	if (!MakeFolder(output) || !MakeFolder(output + "/icons")
		|| !MakeFolder(output + "/images")) {
		fprintf(stderr, "cannot create %s\n", output.c_str());
		return 1;
	}
	for (manual::Files::const_iterator file = files.begin(); file != files.end(); ++file) {
		if (!Write(output + "/" + file->first, file->second)) {
			fprintf(stderr, "cannot write %s\n", file->first.c_str());
			return 1;
		}
	}

	for (std::set<std::string>::const_iterator name = pictures.begin();
			name != pictures.end(); ++name) {
		std::string from = *name == "inkwell.png" ? argv[2] : root + "/images/" + *name;
		std::string contents;
		if (!Read(from, contents) || !Write(output + "/images/" + *name, contents)) {
			fprintf(stderr, "cannot copy %s\n", from.c_str());
			return 1;
		}
	}
	printf("Manual written to %s\n", output.c_str());
	return 0;
}
