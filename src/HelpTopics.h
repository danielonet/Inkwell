/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef HELP_TOPICS_H
#define HELP_TOPICS_H


#include <string>

#include "FileType.h"


// The manual's page names and the web addresses of the Help menu. No Haiku
// headers: the program and the manual's generator share it.
namespace help {

extern const char* const kRepositoryUrl;
extern const char* const kBugUrl;
extern const char* const kRequestUrl;
extern const char* const kReleasesUrl;

/*! A type's name as used inside a sentence, such as "JSON" or "plain text". */
const char*	TypeTitle(FileType type);

/*! A short name for a type, safe in file names. */
const char*	TypeSlug(FileType type);

/*! The file name of a type's page in the manual. */
std::string	TypePage(FileType type);

}	// namespace help


#endif	// HELP_TOPICS_H
