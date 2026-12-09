/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include <unistd.h>

#include <Application.h>
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Messenger.h>
#include <Mime.h>
#include <Path.h>
#include <Roster.h>
#include <String.h>
#include <WebPage.h>

#include "MainWindow.h"
#include "SplashWindow.h"

static const char* const kAppSignature = "application/x-vnd.Inkwell";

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
		_RegisterApp();
		_UseCacheFolder();
		BWebPage::InitializeOnce();
		BWebPage::SetCacheModel(B_WEBKIT_CACHE_MODEL_DOCUMENT_VIEWER);
		fWindow->Show();
		if (SplashWindow::ShowAtStartup())
			AboutRequested();
	}

	// The welcome window doubles as the About window.
	virtual void AboutRequested()
	{
		if (fSplash.IsValid())
			return;		// already open, and kept in front
		SplashWindow* splash = new SplashWindow();
		fSplash = BMessenger(splash);
		splash->Show();
	}

	// Files opened with Tracker. Markdown and rich text are shown for reading.
	virtual void RefsReceived(BMessage* message)
	{
		BMessage refs(*message);
		refs.SetBool("reading", true);
		fWindow->PostMessage(&refs);
	}

	// Files named on the command line, relative to the caller's folder.
	virtual void ArgvReceived(int32 argc, char** argv)
	{
		const char* folder = NULL;
		if (CurrentMessage() != NULL)
			CurrentMessage()->FindString("cwd", &folder);

		BMessage refs(B_REFS_RECEIVED);
		for (int32 i = 1; i < argc; i++) {
			BString path(argv[i]);
			if (argv[i][0] != '/' && folder != NULL)
				path.SetToFormat("%s/%s", folder, argv[i]);

			entry_ref ref;
			BEntry entry(path.String());
			if (entry.Exists() && entry.GetRef(&ref) == B_OK)
				refs.AddRef("refs", &ref);
		}
		if (refs.HasRef("refs"))
			fWindow->PostMessage(&refs);
	}

private:
	// Haiku keeps what an application registered first, also after an update.
	// Registering again brings Tracker's "Open with" up to this version's file
	// types. It does not wait for the answer.
	void _RegisterApp()
	{
		app_info app;
		if (GetAppInfo(&app) != B_OK)
			return;
		BPath path(&app.ref);
		if (path.InitCheck() == B_OK) {
			create_app_meta_mime(path.Path(), false, false,
				B_UPDATE_MIME_INFO_FORCE_UPDATE_ALL);
		}
	}

	// WebKit writes its cookie database into the current folder, which must
	// not be wherever the user happened to start Inkwell from.
	void _UseCacheFolder()
	{
		BPath path;
		if (find_directory(B_USER_CACHE_DIRECTORY, &path) != B_OK
			|| path.Append("Inkwell") != B_OK
			|| create_directory(path.Path(), 0755) != B_OK
			|| chdir(path.Path()) != 0) {
			chdir("/tmp");
		}
	}

	MainWindow*	fWindow;
	BMessenger	fSplash;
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
