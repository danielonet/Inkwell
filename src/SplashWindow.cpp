/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "SplashWindow.h"

#include <AppFileInfo.h>
#include <Application.h>
#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <File.h>
#include <LayoutBuilder.h>
#include <Roster.h>
#include <String.h>
#include <StringView.h>
#include <TranslationUtils.h>
#include <TranslatorFormats.h>
#include <View.h>

#include "Settings.h"

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "SplashWindow"


static const char* const kSettingKey = "splash";
static const uint32 MSG_TOGGLE_SPLASH = 'tgsl';
static const float kPictureSize = 320;


namespace {

// The picture stored in the application's resources.
class PictureView : public BView {
public:
	explicit PictureView(BBitmap* bitmap)
		:
		BView("picture", B_WILL_DRAW),
		fBitmap(bitmap)
	{
		BSize size(kPictureSize - 1, kPictureSize - 1);
		SetExplicitMinSize(size);
		SetExplicitMaxSize(size);
	}

	virtual ~PictureView()
	{
		delete fBitmap;
	}

	virtual void Draw(BRect)
	{
		DrawBitmap(fBitmap, fBitmap->Bounds(), Bounds(),
			B_FILTER_BITMAP_BILINEAR);
	}

private:
	BBitmap*	fBitmap;
};

}	// namespace


// "Version 1.2.3", as recorded in the application's resources.
static BString
VersionText()
{
	app_info app;
	version_info version;
	BFile file;
	BAppFileInfo info;
	if (be_app->GetAppInfo(&app) != B_OK
		|| file.SetTo(&app.ref, B_READ_ONLY) != B_OK
		|| info.SetTo(&file) != B_OK
		|| info.GetVersionInfo(&version, B_APP_VERSION_KIND) != B_OK) {
		return BString();
	}

	BString text(B_TRANSLATE("Version %number%"));
	BString number;
	number.SetToFormat("%" B_PRIu32 ".%" B_PRIu32 ".%" B_PRIu32,
		version.major, version.middle, version.minor);
	text.ReplaceFirst("%number%", number);
	return text;
}


static BStringView*
CenteredText(const char* text, const BFont* font = be_plain_font)
{
	BStringView* view = new BStringView(NULL, text);
	view->SetFont(font);
	view->SetAlignment(B_ALIGN_CENTER);
	view->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	return view;
}


SplashWindow::SplashWindow()
	:
	BWindow(BRect(0, 0, 100, 100), B_TRANSLATE("Welcome to Inkwell"),
		B_TITLED_WINDOW_LOOK, B_MODAL_APP_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE
			| B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
	fDontShow(NULL)
{
	BFont title(be_bold_font);
	title.SetSize(be_bold_font->Size() * 1.8f);

	fDontShow = new BCheckBox("dont show",
		B_TRANSLATE("Don't show this at startup"),
		new BMessage(MSG_TOGGLE_SPLASH));
	fDontShow->SetValue(ShowAtStartup() ? B_CONTROL_OFF : B_CONTROL_ON);

	BButton* close = new BButton("close", B_TRANSLATE("Get started"),
		new BMessage(B_QUIT_REQUESTED));

	BLayoutBuilder::Group<> layout(this, B_VERTICAL, B_USE_SMALL_SPACING);
	layout.SetInsets(B_USE_WINDOW_INSETS);

	BBitmap* bitmap = BTranslationUtils::GetBitmap(B_JPEG_FORMAT, "splash");
	if (bitmap != NULL) {
		layout.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(new PictureView(bitmap))
			.AddGlue()
		.End();
	}

	layout
		.Add(CenteredText(B_TRANSLATE("Welcome to Inkwell"), &title))
		.Add(CenteredText(
			B_TRANSLATE("A native Haiku editor for Markdown, RTF and plain text")))
		.Add(CenteredText(VersionText().String()))
		.AddStrut(B_USE_SMALL_SPACING)
		.Add(CenteredText(
			B_UTF8_COPYRIGHT " 2026 Daniel Dreichlinger"))
		.Add(CenteredText(B_TRANSLATE("Free software under the MIT License")))
		.Add(CenteredText("github.com/danielonet/Inkwell"))
		.AddStrut(B_USE_DEFAULT_SPACING)
		.AddGroup(B_HORIZONTAL)
			.Add(fDontShow)
			.AddGlue()
			.Add(close)
		.End();

	SetDefaultButton(close);
	CenterOnScreen();
}


void
SplashWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case MSG_TOGGLE_SPLASH:
			Settings::SetBool(kSettingKey,
				fDontShow->Value() != B_CONTROL_ON);
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


bool
SplashWindow::ShowAtStartup()
{
	return Settings::GetBool(kSettingKey, true);
}
