/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef PRINT_TEXT_H
#define PRINT_TEXT_H


#include <string>

#include <Message.h>
#include <SupportDefs.h>


/*! Asks for the paper and the margins; `settings` is replaced by the choice, which the next
	calls reuse. B_CANCELED if the user cancels. */
status_t	PageSetup(BMessage** settings);

/*! Asks what to print, then prints `text` in a fixed font, wrapped to the page. B_CANCELED if the
	user cancels. `settings` as for PageSetup(). */
status_t	PrintText(const char* jobName, const std::string& text, BMessage** settings);


#endif	// PRINT_TEXT_H
