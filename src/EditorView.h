/*
 * Copyright 2026 Daniel Dreichlinger
 * Distributed under the terms of the MIT License.
 */
#ifndef EDITOR_VIEW_H
#define EDITOR_VIEW_H


#include <string>
#include <vector>

#include <Entry.h>
#include <Font.h>
#include <Messenger.h>
#include <TextView.h>
#include <View.h>

#include "Highlight.h"
#include "Spell.h"
#include "TextFacts.h"
#include "Theme.h"
#include "Tidy.h"

class BMessageRunner;
class BScrollBar;
class BScrollView;
class BSplitView;
class LineNumberView;
class MarkdownView;
class PagedView;
class RichTextView;


// Sent to the notify target whenever a document's modified state flips.
enum {
	MSG_MODIFIED_CHANGED	= 'edmc',
	MSG_TEXT_CHANGED		= 'edtc',	// every edit, sent to the change target
	MSG_PREVIEW_UPDATE		= 'edpu',
	MSG_SPELLING_CHANGED	= 'edsc',	// personal word added: recheck all tabs
	MSG_FACTS_CHANGED		= 'edfc',	// the window's status bar needs counting again
	MSG_ASK_LINE			= 'edgl'	// sent to the window: ask for a line to go to
};


/*! A document's text: tracks changes, colors code and underlines mistakes. */
class EditorText : public BTextView {
public:
	explicit					EditorText(const char* name);
	virtual						~EditorText();

	virtual	void				AttachedToWindow();
	virtual	void				DetachedFromWindow();
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				ScrollTo(BPoint where);
			using BTextView::ScrollTo;
	virtual	void				FrameResized(float width, float height);

			bool				IsModified() const { return fModified; }
			void				SetModified(bool modified);
			void				SetNotifyTarget(const BMessenger& target);
			void				SetChangeTarget(const BMessenger& target);

			rgb_color			TextColor() const { return fTextColor; }
			void				ApplyTheme(const Theme& theme);

	/*! With `markdown`, code and link targets are not checked. */
			void				SetSpellChecking(bool active, bool markdown);

	/*! Call once, before the theme and the text are set. */
			void				SetFileType(FileType type);
			void				SetColoring(bool on);

	/*! The width of a tab in characters. */
			int32				TabColumns() const;
	/*! The size of the text in percent of the usual one. */
			void				SetZoom(int percent);
			int					Zoom() const { return fZoom; }
			const BFont&		TextFont() const { return fFont; }
	/*! Marks for tabs and spaces, and for line breaks (LF and CR). */
			void				SetInvisibles(bool tabsAndSpaces, bool lineBreaks);

	/*! Selects the next match, from the selection on; false if there is none. */
			bool				FindText(const std::string& needle, bool forward, bool matchCase,
									bool* wrapped);
	/*! Replaces the selection if it is a match. */
			bool				ReplaceSelection(const std::string& needle,
									const std::string& replacement, bool matchCase);
	/*! As one step that Undo takes back; returns how many were replaced. */
			int32				ReplaceAll(const std::string& needle,
									const std::string& replacement, bool matchCase);
	/*! The line numbers beside the text, kept in step with it. */
			void				SetGutter(LineNumberView* gutter) { fGutter = gutter; }

	/*! Whether indentation that breaks the file is underlined. */
			bool				HasProblems() const { return !fProblems.empty(); }
	/*! What Undo would do: false if nothing; `isRedo` says it would take an Undo back. */
			bool				UndoAvailable(bool* isRedo) const;
	/*! Replaces the whole text as one step, which Undo takes back. */
			void				Rewrite(const std::string& result);

protected:
	virtual	void				InsertText(const char* text, int32 length,
									int32 offset, const text_run_array* runs);
	virtual	void				DeleteText(int32 fromOffset, int32 toOffset);

private:
			void				_ScheduleHighlight();
			void				_SchedulePaint();
			void				_Analyze();
			void				_Paint();
			void				_Recolor();
			bool				_NeedsAnalysis() const;
			void				_ForgetRewrite();
			void				_Replace(const std::string& result);
			const tidy::Problem* _ProblemAt(int32 offset) const;
			void				_ShowProblem(BPoint where,
									const tidy::Problem& problem);
			void				_DrawSquiggle(int32 begin, int32 end,
									BRect updateRect);
			void				_ScheduleSpellCheck();
			void				_RunSpellCheck();
			void				_ShiftMisspellings(int32 offset, int32 delta);
			const spell::Range*	_MisspellingAt(int32 offset) const;
			void				_ShowSuggestions(BPoint where,
									const spell::Range& range);
			void				_ShowContextMenu(BPoint where);
			void				_DrawInvisibles(BRect updateRect);
			void				_DrawInactiveSelection(BRect updateRect);
			void				_DrawMark(const char* mark, BPoint at, float width);

private:
			bool				fModified;
			rgb_color			fTextColor;
			rgb_color			fSquiggleColor;
			BMessenger			fTarget;
			BMessenger			fChangeTarget;

			bool				fSpellActive;
			bool				fMarkdown;
			std::vector<spell::Range> fMisspelled;
			BMessageRunner*		fSpellRunner;

			FileType			fType;
			FileType			fSyntax;		// FILE_UNKNOWN: no colors
			bool				fColoring;
			bool				fHighlightPending;
			bool				fPaintPending;
			rgb_color			fSyntaxColors[SYNTAX_COUNT];
			std::vector<uint8_t> fWanted;		// what each byte should be
			std::vector<uint8_t> fKinds;		// what each byte is shown as

			std::vector<tidy::Problem> fProblems;
			std::string			fOtherText;		// before the last rewrite
			bool				fCanSwap;
			bool				fSwapIsRedo;	// Undo would bring the change back
			bool				fRewriting;
			LineNumberView*		fGutter;
			BFont				fFont;
			int					fZoom;
			bool				fShowSpaces;
			bool				fShowBreaks;
};


// Which panes of a Markdown file are visible.
enum ViewMode {
	VIEW_EDITOR,
	VIEW_SPLIT,
	VIEW_PREVIEW
};


/*!
	One open file: an editor, with a preview for Markdown, or a RichTextView. With `paged` it is
	a read-only PagedView instead, for files too big to load.
*/
class EditorView : public BView {
public:
								EditorView(const entry_ref& ref, bool paged = false);
	virtual						~EditorView();

	virtual	void				AttachedToWindow();
	virtual	void				MessageReceived(BMessage* message);

			const entry_ref&	Ref() const { return fRef; }
			bool				IsModified() const;
	/*! Like IsModified(), but sure to include the latest keystroke. */
			bool				CheckModified();
			void				SetNotifyTarget(const BMessenger& target);

			bool				IsMarkdown() const { return fPreview != NULL; }
			bool				IsRtf() const { return fRich != NULL; }
			RichTextView*		RichText() const { return fRich; }
			ViewMode			Mode() const { return fMode; }
	/*! Markdown files only. */
			void				SetMode(ViewMode mode);
			void				FocusVisiblePane();

			void				ApplyTheme(const Theme& theme);
			void				SetWebImages(bool allowed);
			void				SetSyntaxColors(bool on);

			void				UpdateSpelling();

			FileType			Type() const { return fType; }
	/*! Lines of text, not counting word wrap; -1 for rich text. */
			int32				LineCount() const;
			bool				HasProblems() const;
	/*! Counts the text for the status bar; false for rich text. */
			bool				Measure(facts::TextFacts& result) const;
			int32				TabColumns() const;
	/*! False, with the line, if the file is not well formed. */
			bool				Prettify(tidy::Layout layout, size_t& errorLine);
	/*! 1 is the first line; beyond the last goes to the last. */
			void				GoToLine(int32 line);
			void				SetLineNumbers(bool show);

	/*! The size of the text, and of a Markdown preview, in percent. */
			void				SetZoom(int percent);
			void				SetInvisibles(bool tabsAndSpaces, bool lineBreaks);
	/*! Without word wrap a long line runs on, and a scroll bar moves along it. */
			void				SetWordWrap(bool wrap);
	/*! The text, for printing; empty for rich text. */
			std::string			PlainText() const;
	/*! Plain and Markdown text only. The others return false or 0. */
			bool				FindText(const std::string& needle, bool forward, bool matchCase,
									bool* wrapped);
			bool				ReplaceSelection(const std::string& needle,
									const std::string& replacement, bool matchCase);
			int32				ReplaceAll(const std::string& needle,
									const std::string& replacement, bool matchCase);
	/*! The selected text, for filling in the find field. */
			std::string			SelectedText() const;
	/*! What Undo would do: false if nothing; `isRedo` says it would take an Undo back. */
			bool				UndoState(bool* isRedo) const;
			bool				HasSelection() const;
			void				DeleteSelection();
			void				AlignColumns();
			void				CompactColumns();
			void				IndentWithTabs();
			void				IndentWithSpaces();
			void				FixIndentation();

	/*! For binary files: they can be looked at, but not changed. */
			void				SetReadOnly();
			bool				IsReadOnly() const { return fReadOnly; }
			bool				IsPaged() const { return fPaged != NULL; }
			PagedView*			Paged() const { return fPaged; }

	/*! Markdown and rich text that can be changed: see SetReading(). */
			bool				CanRead() const;
	/*!
		Shows only the document, read-only and laid out for reading, or the editor again.
		Editing shows a Markdown file's text beside its preview.
	*/
			void				SetReading(bool reading);
			bool				IsReading() const { return fReading; }

	/*! Whether the text is in memory. Tabs of the window are unloaded when memory runs short. */
			bool				IsLoaded() const { return !fUnloaded; }
	/*! Plain and Markdown text without unsaved changes; not the tab being shown. */
			bool				CanUnload();
	/*! An estimate of the bytes in memory; 0 when unloaded. */
			int64				MemoryEstimate() const;
	/*! Drops the text and the preview, keeping the place in the file. */
			void				Unload();
	/*! Reads an unloaded file again, at the place where it was left. */
			status_t			EnsureLoaded();
			uint64				LastShown() const { return fLastShown; }
			void				SetLastShown(uint64 when) { fLastShown = when; }

			status_t			Load();
			status_t			Save();
	/*! Writes the text to another file, leaving this document and its file as they are. */
			status_t			SaveCopy(const entry_ref& target);

	/*! Whether the file on disk now holds something new. Says so once. */
			bool				CheckDiskChange();
	/*! Loads the file again, staying near the same place in the text. */
			status_t			Reload();
	/*! For a document that differs from its file without having been edited. */
			void				MarkModified();

private:
			void				_SchedulePreviewUpdate();
			void				_UpdatePreview();

			std::string			_Text() const;
			status_t			_WriteTo(const entry_ref& ref, bool isOwnFile);

private:
			entry_ref			fRef;
			FileType			fType;
			EditorText*			fText;			// NULL for rich text
			BScrollBar*			fWrapBar;		// shown without word wrap
			BScrollView*		fTextScroll;
			LineNumberView*		fGutter;		// NULL for rich text
			RichTextView*		fRich;			// NULL for other files
			MarkdownView*		fPreview;		// NULL for non-Markdown files
			BSplitView*			fSplit;			// NULL for non-Markdown files
			ViewMode			fMode;
			PagedView*			fPaged;			// NULL unless the file is too big to load
			bool				fReadOnly;
			bool				fReading;
			bool				fWordWrap;
			bool				fUnloaded;
			bool				fSyntaxOn;
			int32				fUnloadedLine;
			BPoint				fUnloadedScroll;
			uint64				fLastShown;
			bool				fGutterShown;
			BMessageRunner*		fPreviewRunner;
			size_t				fDiskHash;		// of the file as last seen
};


#endif	// EDITOR_VIEW_H
