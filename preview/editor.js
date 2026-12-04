/* The editable rich text page. The application calls the inkwell* functions;
 * the page reports back by changing the document title. */
(function () {
'use strict';

var editor = document.getElementById('editor');
var sheet = document.getElementById('sheet');
var marksLayer = document.getElementById('marks');
var page = { width: 612, left: 72, right: 72, top: 72, bottom: 72 };
var version = 0;		// counts changes
var events = 0;
var marks = [];			// misspelled words: { range, word, id }
var blocks = [];		// text of the last inkwellTexts()
var pendingSize = 0;	// size for what is typed next, in points
var scheduled = false;

// The picture a tab is made of; the same as the application writes.
var TAB_SOURCE = 'data:image/gif;base64,'
	+ 'R0lGODlhAQABAIAAAAAAAP///yH5BAEAAAAALAAAAAABAAEAAAIBRAA7';

function tell(what) {
	document.title = what;
}

function report(name, rest) {
	events++;
	tell('inkwell-' + name + ':' + events + (rest ? ':' + rest : ''));
}

function changed() {
	version++;
	report('changed', version);
	scheduleLayout();
}

// ---- layout

function fitSheet() {
	// Narrow panes get narrower margins rather than a horizontal scroll bar.
	var limit = window.innerWidth * 0.06 * 0.75;
	sheet.style.maxWidth = page.width + 'pt';
	sheet.style.marginLeft = 'auto';
	sheet.style.marginRight = 'auto';
	sheet.style.paddingLeft = Math.min(page.left, limit) + 'pt';
	sheet.style.paddingRight = Math.min(page.right, limit) + 'pt';
	sheet.style.paddingTop = Math.min(page.top, limit) + 'pt';
	sheet.style.paddingBottom = Math.min(page.bottom, limit) + 'pt';
}

// Gives every tab the width that takes it to the next tab stop.
function layoutTabs() {
	var tabs = editor.querySelectorAll('img.t');
	var i;
	for (i = 0; i < tabs.length; i++)
		tabs[i].style.width = '0px';
	for (i = 0; i < tabs.length; i++) {
		var tab = tabs[i];
		var block = tab.parentNode;
		while (block !== editor && block.tagName !== 'DIV'
				&& block.tagName !== 'P') {
			block = block.parentNode;
		}
		var style = window.getComputedStyle(block);
		// Tab stops only make sense where lines start at the left.
		if (style.textAlign === 'center' || style.textAlign === 'right') {
			tab.style.width = '48px';
			continue;
		}
		var margin = block === editor ? 0 : parseFloat(style.marginLeft) || 0;
		var indent = parseFloat(style.textIndent) || 0;
		var x = tab.getBoundingClientRect().left
			- block.getBoundingClientRect().left + margin;
		var next = 0;
		var stops = (block.getAttribute('data-tabs') || '').split(' ');
		for (var k = 0; k < stops.length; k++) {
			var stop = parseInt(stops[k], 10) / 15;	// twips to pixels
			if (stop > x + 0.5) {
				next = stop;
				break;
			}
		}
		// With a hanging indent, the indent is a tab stop too.
		if (indent < 0 && margin > x + 0.5 && (!next || margin < next))
			next = margin;
		if (!next)
			next = (Math.floor((x + 0.5) / 48) + 1) * 48;
		tab.style.width = (next - x) + 'px';
	}
}

function drawMarks() {
	marksLayer.textContent = '';
	var kept = [];
	for (var i = 0; i < marks.length; i++) {
		var mark = marks[i];
		if (mark.range.toString() !== mark.word)
			continue;	// edited since it was checked
		kept.push(mark);
		var rects = mark.range.getClientRects();
		for (var k = 0; k < rects.length; k++) {
			var line = document.createElement('div');
			line.style.left = (rects[k].left + window.pageXOffset) + 'px';
			line.style.top = (rects[k].bottom + window.pageYOffset - 2) + 'px';
			line.style.width = rects[k].width + 'px';
			marksLayer.appendChild(line);
		}
	}
	marks = kept;
}

// Relative luminance of a computed color, or -1 if there is none.
function luminance(color) {
	var v = (color.match(/[\d.]+/g) || []).map(Number);
	if (v.length < 3 || v[3] === 0)
		return -1;
	var parts = v.slice(0, 3).map(function (c) {
		c /= 255;
		return c <= 0.03928 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4);
	});
	return 0.2126 * parts[0] + 0.7152 * parts[1] + 0.0722 * parts[2];
}

// Text in the theme's color can vanish on a highlight or cell shading of the
// document (light text on yellow in dark themes). A class, which is not saved,
// makes it black or white there. Text with its own color is left alone.
function readableHighlights() {
	var old = editor.querySelectorAll('.on-light, .on-dark');
	var i;
	for (i = 0; i < old.length; i++)
		old[i].classList.remove('on-light', 'on-dark');

	var ink = window.getComputedStyle(sheet).color;
	var elements = editor.querySelectorAll('[style*="background"]');
	for (i = 0; i < elements.length; i++) {
		var style = window.getComputedStyle(elements[i]);
		var behind = luminance(style.backgroundColor);
		if (behind < 0 || style.color !== ink)
			continue;
		var text = luminance(ink);
		var contrast = (Math.max(text, behind) + 0.05)
			/ (Math.min(text, behind) + 0.05);
		if (contrast < 4.5)
			elements[i].classList.add(behind > 0.18 ? 'on-light' : 'on-dark');
	}
}

function layout() {
	scheduled = false;
	readableHighlights();
	layoutTabs();
	drawMarks();
}

function scheduleLayout() {
	if (!scheduled) {
		scheduled = true;
		window.setTimeout(layout, 20);
	}
}

// ---- editing

function selectionSize() {
	if (pendingSize)
		return pendingSize;
	var node = window.getSelection().anchorNode;
	if (!node)
		return 12;
	var range = window.getSelection().getRangeAt(0);
	node = range.startContainer;
	if (node.nodeType === 1 && node.childNodes[range.startOffset])
		node = node.childNodes[range.startOffset];
	else if (node.nodeType === 3 && range.startOffset === node.length
			&& !range.collapsed && node.nextSibling)
		node = node.nextSibling;
	while (node.firstChild)
		node = node.firstChild;
	if (node.nodeType !== 1)
		node = node.parentNode;
	return Math.round(parseFloat(window.getComputedStyle(node).fontSize)
		* 0.75 * 2) / 2;
}

// execCommand only knows seven sizes: use the largest as a marker and give
// the marked text the wanted size.
function applySize(size) {
	var fonts = editor.querySelectorAll('font[size="7"]');
	for (var i = 0; i < fonts.length; i++) {
		fonts[i].removeAttribute('size');
		fonts[i].style.fontSize = size + 'pt';
		var inner = fonts[i].querySelectorAll('[style], [data-size]');
		for (var k = 0; k < inner.length; k++) {
			inner[k].style.fontSize = '';
			inner[k].removeAttribute('data-size');
		}
	}
	return fonts.length;
}

function changeSize(delta) {
	if (!window.getSelection().rangeCount)
		return;
	var size = Math.max(6, Math.min(96, selectionSize() + delta));
	var collapsed = window.getSelection().isCollapsed;
	pendingSize = collapsed ? size : 0;
	document.execCommand('styleWithCSS', false, false);
	document.execCommand('fontSize', false, '7');
	applySize(size);
	if (!collapsed)
		changed();
}

// Inserted as a picture so that it takes the format of the text around it.
function insertTab() {
	document.execCommand('insertImage', false, TAB_SOURCE);
	var images = editor.querySelectorAll('img:not(.t)');
	for (var i = 0; i < images.length; i++) {
		if (images[i].getAttribute('src') === TAB_SOURCE) {
			images[i].className = 't';
			images[i].alt = '\t';
		}
	}
	scheduleLayout();
}

function insertPlainText(text) {
	var lines = text.replace(/\r\n?/g, '\n').split('\n');
	for (var i = 0; i < lines.length; i++) {
		if (i > 0)
			document.execCommand('insertParagraph');
		var parts = lines[i].split('\t');
		for (var k = 0; k < parts.length; k++) {
			if (k > 0)
				insertTab();
			if (parts[k])
				document.execCommand('insertText', false, parts[k]);
		}
	}
}

editor.addEventListener('input', function () {
	if (pendingSize)
		applySize(pendingSize);
	changed();
});

editor.addEventListener('keydown', function (event) {
	if (event.keyCode === 9 && !event.ctrlKey && !event.altKey) {
		event.preventDefault();
		if (!event.shiftKey)
			insertTab();
		return;
	}
	if (event.keyCode >= 33 && event.keyCode <= 40)
		pendingSize = 0;	// the caret moves
	if (event.keyCode === 13 && !event.shiftKey) {
		// The new paragraph copies the old one, but not its page break.
		window.setTimeout(function () {
			var node = window.getSelection().anchorNode;
			while (node && node !== editor) {
				if (node.nodeType === 1 && node.classList.contains('pb')
						&& node.previousElementSibling
						&& node.previousElementSibling.classList.contains('pb')) {
					node.classList.remove('pb');
				}
				node = node.parentNode;
			}
			scheduleLayout();
		}, 0);
	}
});

editor.addEventListener('mousedown', function () {
	pendingSize = 0;
});

// A click places the caret; with the command key it follows a link.
document.addEventListener('click', function (event) {
	var node = event.target;
	while (node && node !== editor) {
		if (node.tagName === 'A') {
			event.preventDefault();
			if (event.ctrlKey || event.metaKey)
				report('link', node.getAttribute('href'));
			return;
		}
		node = node.parentNode;
	}
});

// Only plain text comes in from outside: other markup could not be saved.
editor.addEventListener('paste', function (event) {
	event.preventDefault();
	insertPlainText(event.clipboardData.getData('text/plain'));
});

document.addEventListener('dragover', function (event) {
	event.preventDefault();
});

document.addEventListener('drop', function (event) {
	event.preventDefault();
});

editor.addEventListener('contextmenu', function (event) {
	for (var i = 0; i < marks.length; i++) {
		var rects = marks[i].range.getClientRects();
		for (var k = 0; k < rects.length; k++) {
			var r = rects[k];
			if (event.clientX >= r.left && event.clientX <= r.right
					&& event.clientY >= r.top && event.clientY <= r.bottom) {
				event.preventDefault();
				report('spell', i + ':' + Math.round(event.clientX) + ':'
					+ Math.round(event.clientY) + ':' + marks[i].word);
				return;
			}
		}
	}
});

window.addEventListener('resize', function () {
	fitSheet();
	scheduleLayout();
});

// ---- called by the application

window.inkwellLoad = function (html, size) {
	var values = size.split(' ').map(Number);
	page = { width: values[0], left: values[1], right: values[2],
		top: values[3], bottom: values[4] };
	editor.innerHTML = html;
	marks = [];
	version = 0;
	fitSheet();
	layout();
	document.execCommand('defaultParagraphSeparator', false, 'div');
	var first = editor.querySelector('div');
	if (first) {
		var range = document.createRange();
		range.setStart(first, 0);
		range.collapse(true);
		window.getSelection().removeAllRanges();
		window.getSelection().addRange(range);
	}
	editor.focus();
	window.scrollTo(0, 0);
};

window.inkwellColors = function (colors) {
	var names = ['paper', 'ink', 'desk', 'link', 'squiggle', 'grid'];
	var values = colors.split(' ');
	for (var i = 0; i < names.length; i++)
		document.documentElement.style.setProperty('--' + names[i], values[i]);
	scheduleLayout();
};

window.inkwellHtml = function () {
	return editor.innerHTML;
};

window.inkwellVersion = function () {
	return String(version);
};

window.inkwellCommand = function (name, argument) {
	editor.focus();
	if (name === 'bigger') {
		changeSize(1);
	} else if (name === 'smaller') {
		changeSize(-1);
	} else if (name === 'insert') {
		insertPlainText(argument);
	} else if (name === 'selectAll') {
		document.execCommand('selectAll');
	} else {
		document.execCommand('styleWithCSS', false, true);
		document.execCommand(name);
		changed();
	}
};

// One line per paragraph, for the spell checker.
window.inkwellTexts = function () {
	blocks = [];
	var current = null;
	var gap = false;
	var walker = document.createTreeWalker(editor,
		NodeFilter.SHOW_TEXT | NodeFilter.SHOW_ELEMENT);
	var node;
	while ((node = walker.nextNode())) {
		if (node.nodeType === 1) {
			// Line breaks, tabs and pictures separate words.
			if (node.tagName === 'BR' || node.tagName === 'IMG')
				gap = true;
			continue;
		}
		var block = node.parentNode;
		while (block !== editor && !/^(DIV|P|TD|LI)$/.test(block.tagName))
			block = block.parentNode;
		if (!current || current.block !== block) {
			current = { block: block, text: '', parts: [] };
			blocks.push(current);
		} else if (gap) {
			current.text += ' ';
		}
		gap = false;
		current.parts.push({ node: node, start: current.text.length });
		current.text += node.data.replace(/[\n\t]/g, ' ');
	}
	return blocks.map(function (b) { return b.text; }).join('\n');
};

function position(block, offset, isEnd) {
	for (var i = block.parts.length - 1; i >= 0; i--) {
		var part = block.parts[i];
		if (part.start < offset || (!isEnd && part.start === offset)) {
			return { node: part.node,
				offset: Math.min(offset - part.start, part.node.length) };
		}
	}
	return { node: block.parts[0].node, offset: 0 };
}

// "block,start,end;..." with offsets into the lines of inkwellTexts().
window.inkwellMarks = function (list) {
	marks = [];
	var entries = list ? list.split(';') : [];
	for (var i = 0; i < entries.length; i++) {
		var v = entries[i].split(',').map(Number);
		var block = blocks[v[0]];
		if (!block)
			continue;
		var start = position(block, v[1], false);
		var end = position(block, v[2], true);
		if (!start.node.parentNode || !end.node.parentNode
				|| v[1] > block.text.length) {
			continue;
		}
		var range = document.createRange();
		range.setStart(start.node, start.offset);
		range.setEnd(end.node, end.offset);
		marks.push({ range: range,
			word: block.text.substring(v[1], v[2]) });
	}
	drawMarks();
};

window.inkwellReplace = function (index, replacement) {
	var mark = marks[Number(index)];
	if (!mark || mark.range.toString() !== mark.word)
		return;
	editor.focus();
	window.getSelection().removeAllRanges();
	window.getSelection().addRange(mark.range.cloneRange());
	document.execCommand('insertText', false, replacement);
};

tell('inkwell-ready');
}());
