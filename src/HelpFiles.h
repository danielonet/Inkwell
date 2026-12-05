/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef HELP_FILES_H
#define HELP_FILES_H


#include <Entry.h>


// Where the installed manual and samples are, and opening them.
namespace HelpFiles {

/*! Opens a page of the manual in the web browser; B_ENTRY_NOT_FOUND without one. */
status_t	OpenPage(const char* page);

/*! The folder of sample files. */
status_t	FindSamples(entry_ref& folder);

}	// namespace HelpFiles


#endif	// HELP_FILES_H
