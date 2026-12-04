/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */

#include <Application.h>
#include <Entry.h>
#include <Path.h>
#include <String.h>
#include <WebPage.h>

#include <unistd.h>

#include "MainWindow.h"

static const char* kAppSignature = "application/x-vnd.Inkwell";

class InkwellApp : public BApplication {
public:
	InkwellApp()
		:
		BApplication(kAppSignature),
		fWindow(new MainWindow())
	{
	}

	// Files named at launch arrive before this; the window queues them.
	// The Markdown preview needs WebKit, which is set up here, before the
	// window's thread runs and can ask for a page.
	virtual void ReadyToRun()
	{
		BWebPage::InitializeOnce();
		BWebPage::SetCacheModel(B_WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER);
		fWindow->Show();
	}

	// Files opened with Tracker.
	virtual void RefsReceived(BMessage* message)
	{
		fWindow->PostMessage(message);
	}

	// Files named on the command line, relative to the caller's folder.
	virtual void ArgvReceived(int32 argc, char** argv)
	{
		const char* cwd = NULL;
		if (CurrentMessage() != NULL)
			CurrentMessage()->FindString("cwd", &cwd);

		BMessage refs(B_REFS_RECEIVED);
		for (int32 i = 1; i < argc; i++) {
			BString path(argv[i]);
			if (argv[i][0] != '/' && cwd != NULL)
				path.SetToFormat("%s/%s", cwd, argv[i]);

			entry_ref ref;
			BEntry entry(path.String());
			if (entry.Exists() && entry.GetRef(&ref) == B_OK)
				refs.AddRef("refs", &ref);
		}
		if (refs.HasRef("refs"))
			fWindow->PostMessage(&refs);
	}

private:
	MainWindow*	fWindow;
};

int
main()
{
	{
		InkwellApp app;
		app.Run();
	}
	// Skip the exit handlers: WebKit's crash when the main thread's data is
	// torn down. Everything of Inkwell's own has been written by now.
	_exit(0);
}
