/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */


#include "FileIcons.h"

#include <math.h>

#include <string>

#include <File.h>
#include <Font.h>
#include <NodeInfo.h>
#include <View.h>


namespace {

rgb_color
Color(uint32 value)
{
	rgb_color color = {static_cast<uint8>(value >> 16), static_cast<uint8>(value >> 8),
		static_cast<uint8>(value), 255};
	return color;
}


// A point in `rect`, with both coordinates running from 0 to 1.
BPoint
At(const BRect& rect, float x, float y)
{
	return BPoint(rect.left + rect.Width() * x, rect.top + rect.Height() * y);
}


BRect
Part(const BRect& rect, float left, float top, float right, float bottom)
{
	return BRect(At(rect, left, top), At(rect, right, bottom));
}


void
DrawLabel(BView* view, const BRect& rect, const char* label)
{
	BFont font(be_bold_font);
	float size = floorf(rect.Height() * 0.68f);
	font.SetSize(size);
	// Three letters need a smaller size than one.
	float room = rect.Width() - 1;
	while (size > 6 && font.StringWidth(label) > room)
		font.SetSize(--size);
	view->SetFont(&font);

	// Center on the capitals, not on the whole line.
	float capital = size * 0.72f;
	BPoint origin(
		floorf(rect.left + (rect.Width() + 1 - font.StringWidth(label)) / 2),
		floorf(rect.top + (rect.Height() + capital) / 2 + 0.5f));
	view->DrawString(label, origin);
}


void
DrawGear(BView* view, const BRect& rect)
{
	BPoint center = At(rect, 0.5f, 0.5f);
	float radius = rect.Height() * 0.34f;
	view->SetPenSize(2);
	for (int32 i = 0; i < 8; i++) {
		float angle = i * M_PI / 4;
		BPoint direction(cosf(angle), sinf(angle));
		view->StrokeLine(
			BPoint(center.x + direction.x * radius * 0.7f,
				center.y + direction.y * radius * 0.7f),
			BPoint(center.x + direction.x * radius,
				center.y + direction.y * radius));
	}
	view->StrokeEllipse(center, radius * 0.55f, radius * 0.55f);
}


void
DrawGrid(BView* view, const BRect& rect)
{
	BRect table = Part(rect, 0.18f, 0.2f, 0.82f, 0.8f);
	view->StrokeRect(table);
	for (int32 i = 1; i < 3; i++) {
		float y = floorf(table.top + table.Height() * i / 3);
		view->StrokeLine(BPoint(table.left, y), BPoint(table.right, y));
	}
	float x = floorf(table.left + table.Width() / 2);
	view->StrokeLine(BPoint(x, table.top), BPoint(x, table.bottom));
}


void
DrawDatabase(BView* view, const BRect& rect)
{
	BRect top = Part(rect, 0.25f, 0.14f, 0.75f, 0.38f);
	view->StrokeEllipse(top);
	float step = rect.Height() * 0.22f;
	for (int32 i = 1; i <= 2; i++) {
		BRect ring = top.OffsetByCopy(0, step * i);
		view->StrokeArc(ring, 180, 180);
	}
	float middle = (top.top + top.bottom) / 2;
	view->StrokeLine(BPoint(top.left, middle),
		BPoint(top.left, middle + step * 2));
	view->StrokeLine(BPoint(top.right, middle),
		BPoint(top.right, middle + step * 2));
}


void
DrawPicture(BView* view, const BRect& rect)
{
	view->FillEllipse(Part(rect, 0.58f, 0.2f, 0.76f, 0.42f));
	view->FillTriangle(At(rect, 0.14f, 0.8f), At(rect, 0.38f, 0.36f),
		At(rect, 0.62f, 0.8f));
	view->FillTriangle(At(rect, 0.46f, 0.8f), At(rect, 0.66f, 0.52f),
		At(rect, 0.86f, 0.8f));
}


// A zipper down the middle.
void
DrawArchive(BView* view, const BRect& rect)
{
	float middle = floorf((rect.left + rect.right) / 2);
	for (float y = rect.top + 2; y < rect.bottom - 5; y += 4) {
		view->FillRect(BRect(middle - 2, y, middle - 1, y + 1));
		view->FillRect(BRect(middle, y + 2, middle + 1, y + 3));
	}
	view->FillRect(BRect(middle - 2, rect.bottom - 5, middle + 1,
		rect.bottom - 2));
}


// A sheet with a folded corner, for plain and unknown files.
void
DrawPage(BView* view, const BRect& rect, uint32 color, bool lines)
{
	BRect page = Part(rect, 0.14f, 0, 0.86f, 1);
	page.left = floorf(page.left);
	page.right = floorf(page.right);
	float fold = floorf(page.Height() * 0.3f);

	BPoint outline[5] = {
		page.LeftTop(), BPoint(page.right - fold, page.top),
		BPoint(page.right, page.top + fold), page.RightBottom(),
		page.LeftBottom()
	};
	view->SetHighColor(Color(color));
	view->FillPolygon(outline, 5);
	view->SetHighColor(Color(0x6B7280));
	view->StrokePolygon(outline, 5);
	view->StrokeLine(outline[1], BPoint(outline[1].x, outline[2].y));
	view->StrokeLine(BPoint(outline[1].x, outline[2].y), outline[2]);

	if (!lines)
		return;
	for (float y = page.top + fold + 2; y < page.bottom - 1; y += 3) {
		view->StrokeLine(BPoint(page.left + 3, y),
			BPoint(page.right - 3, y));
	}
}


}	// namespace


FileType
FileIcons::TypeOf(const entry_ref& ref)
{
	FileType type = FileTypeForName(ref.name);
	if (!FileTypeNeedsContents(ref.name))
		return type;

	// Only real files: opening a pipe or a device could hang.
	BEntry entry(&ref, true);
	if (!entry.IsFile())
		return type;
	BFile file(&entry, B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return type;

	char mime[B_MIME_TYPE_LENGTH];
	if (BNodeInfo(&file).GetType(mime) != B_OK)
		mime[0] = '\0';
	char buffer[4096];
	ssize_t length = file.Read(buffer, sizeof(buffer));
	std::string start(buffer, length > 0 ? length : 0);
	return DetectFileType(ref.name, mime, start);
}


float
FileIcons::Height(BView* view)
{
	BFont font;
	view->GetFont(&font);
	float height = ceilf(font.Size() * 1.35f);
	return height < 14 ? 14 : height;
}


float
FileIcons::Width(float height)
{
	return ceilf(height * 1.25f);
}


void
FileIcons::DrawFile(BView* view, BRect rect, FileType type)
{
	const FileTypeInfo& info = InfoFor(type);
	view->PushState();
	view->SetDrawingMode(B_OP_OVER);

	if (info.shape == ICON_PAGE || info.shape == ICON_LINES) {
		DrawPage(view, rect, info.color, info.shape == ICON_LINES);
		view->PopState();
		return;
	}

	rgb_color background = Color(info.color);
	view->SetHighColor(background);
	view->FillRoundRect(rect, 3, 3);
	// A faint rim keeps dark badges visible on dark themes.
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	view->SetHighColor(128, 128, 128, 150);
	view->StrokeRoundRect(rect, 3, 3);

	// Text over the badge is smoothed against the badge's color.
	view->SetDrawingMode(B_OP_OVER);
	view->SetLowColor(background);
	view->SetHighColor(Color(TextColorOn(info.color)));
	switch (info.shape) {
		case ICON_GEAR:
			DrawGear(view, rect);
			break;
		case ICON_GRID:
			DrawGrid(view, rect);
			break;
		case ICON_DATABASE:
			DrawDatabase(view, rect);
			break;
		case ICON_PICTURE:
			DrawPicture(view, rect);
			break;
		case ICON_ARCHIVE:
			DrawArchive(view, rect);
			break;
		default:
			DrawLabel(view, rect, info.label);
			break;
	}
	view->PopState();
}


void
FileIcons::DrawFolder(BView* view, BRect rect, bool open)
{
	view->PushState();
	view->SetDrawingMode(B_OP_OVER);

	BRect tab = Part(rect, 0.05f, 0.08f, 0.45f, 0.4f);
	BRect back = Part(rect, 0.05f, 0.24f, 0.9f, 0.94f);
	view->SetHighColor(Color(open ? 0xB9852B : 0xD9A441));
	view->FillRoundRect(tab, 2, 2);
	view->FillRoundRect(back, 2, 2);

	if (open) {
		// The front flap leans outwards.
		BPoint flap[4] = {
			At(rect, 0.22f, 0.48f), At(rect, 1.0f, 0.48f),
			At(rect, 0.86f, 0.94f), At(rect, 0.05f, 0.94f)
		};
		view->SetHighColor(Color(0xF2C766));
		view->FillPolygon(flap, 4);
		view->SetHighColor(Color(0x8F6A22));
		view->StrokePolygon(flap, 4);
	} else {
		view->SetHighColor(Color(0xF2C766));
		view->FillRoundRect(Part(rect, 0.05f, 0.38f, 0.9f, 0.94f), 2, 2);
		view->SetHighColor(Color(0x8F6A22));
		view->StrokeRoundRect(Part(rect, 0.05f, 0.38f, 0.9f, 0.94f), 2, 2);
	}
	view->PopState();
}
