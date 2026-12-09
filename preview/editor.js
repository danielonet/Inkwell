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
var busy = false;		// a command is changing the page
var history = [];		// states for undo: { html, selection }
var at = 0;				// the current one
var typed = 0;			// when the latest state was typed, else 0
var pictures = [];		// long data URLs, kept out of the states
var stateScheduled = false;
var lastState = '';
var readOnly = false;	// the document is read, see reading.js

var SCRIPT_SCALE = 0.65;	// as the application writes it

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
	return pendingSize || sizeAt(caretElement());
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

function setSize(wanted) {
	if (!window.getSelection().rangeCount)
		return;
	var size = Math.max(6, Math.min(96, wanted));
	var collapsed = window.getSelection().isCollapsed;
	pendingSize = collapsed ? size : 0;
	document.execCommand('styleWithCSS', false, false);
	document.execCommand('fontSize', false, '7');
	applySize(size);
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

// ---- undo
//
// WebKit's own undo only knows its editing commands, not the changes made to
// paragraphs here, so the page keeps its own list of states.

function pack(html) {
	return html.replace(/data:image\/[^"]{200,}/g, function (url) {
		var i = pictures.indexOf(url);
		if (i < 0)
			i = pictures.push(url) - 1;
		return 'inkwell-data:' + i;
	});
}

function unpack(html) {
	return html.replace(/inkwell-data:(\d+)/g, function (all, i) {
		return pictures[i];
	});
}

function pathTo(node) {
	var path = [];
	while (node && node !== editor) {
		path.unshift(Array.prototype.indexOf.call(node.parentNode.childNodes,
			node));
		node = node.parentNode;
	}
	return node ? path : null;
}

function nodeAt(path) {
	var node = editor;
	for (var i = 0; node && i < path.length; i++)
		node = node.childNodes[path[i]];
	return node;
}

function saveSelection() {
	var selection = window.getSelection();
	if (!selection.rangeCount)
		return null;
	var a = pathTo(selection.anchorNode);
	var f = pathTo(selection.focusNode);
	return a && f ? [a, selection.anchorOffset, f, selection.focusOffset]
		: null;
}

function restoreSelection(saved) {
	if (!saved)
		return;
	var a = nodeAt(saved[0]);
	var f = nodeAt(saved[2]);
	if (a && f)
		window.getSelection().setBaseAndExtent(a, saved[1], f, saved[3]);
}

// Adds the page as it is now to the states. Typing in one go is one step.
function record(typing) {
	var html = pack(editor.innerHTML);
	if (history[at].html === html)
		return false;
	var now = Date.now();
	var merge = typing && typed && now - typed < 1200
		&& at === history.length - 1 && at > 0;
	var state = { html: html, selection: saveSelection() };
	if (merge) {
		history[at] = state;
	} else {
		history.splice(at + 1);
		history.push(state);
		if (history.length > 200)
			history.shift();
		at = history.length - 1;
	}
	typed = typing ? now : 0;
	return true;
}

function travel(step) {
	if (!history[at + step])
		return;
	at += step;
	typed = 0;
	pendingSize = 0;
	marks = [];
	editor.innerHTML = unpack(history[at].html);
	restoreSelection(history[at].selection);
	changed();
	layout();
	scheduleState();
}

// Runs a change as one step of undo.
function run(change) {
	history[at].selection = saveSelection();
	busy = true;
	change();
	busy = false;
	normalize();
	layout();
	if (record(false))
		changed();
	scheduleState();
}

// The element that makes the text of a node super- or subscript, or null.
function scriptOf(node) {
	for (; node && node !== editor; node = node.parentNode) {
		if (/^(super|sub)$/.test(node.style.verticalAlign))
			return node;
	}
	return null;
}

// Super- and subscript with a size of their own are drawn smaller than it,
// which data-size remembers; other text has its full size.
function normalize() {
	var elements = editor.querySelectorAll('[style], [data-size]');
	for (var i = 0; i < elements.length; i++) {
		var element = elements[i];
		var script = scriptOf(element);
		var size = element.getAttribute('data-size');
		if (script && size === null && /pt$/.test(element.style.fontSize)) {
			size = parseFloat(element.style.fontSize);
			element.setAttribute('data-size', size);
			element.style.fontSize
				= Math.round(size * SCRIPT_SCALE * 100) / 100 + 'pt';
		} else if (!script && size !== null) {
			element.style.fontSize = size + 'pt';
			element.removeAttribute('data-size');
		}
	}
}

// ---- paragraphs

function blockOf(node) {
	while (node && node !== editor) {
		if (node.nodeName === 'DIV' || node.nodeName === 'P')
			return node;
		node = node.parentNode;
	}
	return null;
}

function selectedBlocks() {
	var selection = window.getSelection();
	if (!selection.rangeCount)
		return [];
	var range = selection.getRangeAt(0);
	var all = editor.querySelectorAll('div, p');
	var found = [];
	for (var i = 0; i < all.length; i++) {
		if (!all[i].querySelector('div, p') && range.intersectsNode(all[i]))
			found.push(all[i]);
	}
	// A selection that ends at the start of a paragraph leaves it out.
	if (found.length > 1 && range.endOffset === 0
			&& blockOf(range.endContainer) === found[found.length - 1]) {
		found.pop();
	}
	if (!found.length) {
		// Text typed outside any paragraph.
		document.execCommand('formatBlock', false, 'div');
		var block = blockOf(window.getSelection().anchorNode);
		if (block)
			found.push(block);
	}
	return found;
}

function leftMargin(block) {
	return parseFloat(window.getComputedStyle(block).marginLeft) * 0.75 || 0;
}

function align(value) {
	selectedBlocks().forEach(function (block) {
		block.style.textAlign = value === 'left' ? '' : value;
	});
}

function indent(step) {
	selectedBlocks().forEach(function (block) {
		var margin = Math.max(0, leftMargin(block) + step * 36);
		block.style.marginLeft = margin ? margin + 'pt' : '';
	});
}

// ---- lists
//
// Rich text keeps the bullets and numbers of lists as text: a mark, a tab and
// a hanging indent.

// The text, tabs and line breaks of a paragraph, in order.
function leaves(block) {
	var found = [];
	var walker = document.createTreeWalker(block,
		NodeFilter.SHOW_TEXT | NodeFilter.SHOW_ELEMENT);
	var node;
	while ((node = walker.nextNode())) {
		if (node.nodeType === 3 ? node.data.length
				: node.nodeName === 'IMG' || node.nodeName === 'BR') {
			found.push(node);
		}
	}
	return found;
}

function listInfo(block) {
	var nodes = block ? leaves(block) : [];
	if (!nodes.length || nodes[0].nodeType !== 3)
		return null;
	var match = /^(\u2022|(\d+)[.)])(\t?)/.exec(nodes[0].data);
	if (!match)
		return null;
	var picture = null;
	if (!match[3]) {
		if (match[0].length !== nodes[0].data.length || !nodes[1]
				|| nodes[1].nodeName !== 'IMG' || nodes[1].className !== 't') {
			return null;
		}
		picture = nodes[1];
	}
	return { type: match[2] ? 'number' : 'bullet', number: Number(match[2]),
		text: nodes[0], length: match[0].length, tab: picture,
		empty: nodes.slice(picture ? 2 : 1).every(function (n) {
			return n.nodeName === 'BR';
		}) && nodes[0].data.length === match[0].length };
}

function prune(node) {
	while (node !== editor && node.nodeName !== 'DIV' && !node.firstChild) {
		var parent = node.parentNode;
		parent.removeChild(node);
		node = parent;
	}
}

function removeMarker(block) {
	var info = listInfo(block);
	if (!info)
		return;
	if (info.tab) {
		var holder = info.tab.parentNode;
		holder.removeChild(info.tab);
		prune(holder);
	}
	info.text.data = info.text.data.slice(info.length);
	if (!info.text.data.length) {
		var parent = info.text.parentNode;
		parent.removeChild(info.text);
		prune(parent);
	}
	block.style.marginLeft = '';
	block.style.textIndent = '';
	if (!leaves(block).length)
		block.appendChild(document.createElement('br'));
}

function addMarker(block, mark) {
	var empty = !block.textContent.length && !block.querySelector('img');
	if (empty)
		block.textContent = '';
	var tab = document.createElement('img');
	tab.className = 't';
	tab.alt = '\t';
	tab.src = TAB_SOURCE;
	block.insertBefore(tab, block.firstChild);
	block.insertBefore(document.createTextNode(mark), tab);
	block.style.marginLeft = Math.max(36, leftMargin(block)) + 'pt';
	block.style.textIndent = '-18pt';
	if (empty)
		window.getSelection().collapse(block, 2);
}

// Numbers the list items that follow `block`.
function renumber(block) {
	var info = listInfo(block);
	while (info && info.type === 'number') {
		var next = block.nextElementSibling;
		var following = listInfo(next);
		if (!following || following.type !== 'number')
			return;
		var mark = (info.number + 1) + '.';
		following.text.data = mark + following.text.data.slice(
			String(following.number).length + 1);
		block = next;
		info = listInfo(block);
	}
}

function toggleList(type) {
	var found = selectedBlocks();
	if (!found.length)
		return;
	var off = found.every(function (block) {
		var info = listInfo(block);
		return info && info.type === type;
	});
	var previous = listInfo(found[0].previousElementSibling);
	var after = found[found.length - 1].nextElementSibling;
	var number = previous && previous.type === 'number' ? previous.number : 0;
	found.forEach(function (block) {
		removeMarker(block);
		if (!off) {
			addMarker(block, type === 'bullet' ? '\u2022'
				: (++number) + '.');
		}
	});
	var last = found[found.length - 1];
	if (!off && type === 'number') {
		renumber(last);
		return;
	}
	// The numbers after a gap start again.
	var following = listInfo(after);
	if (following && following.type === 'number') {
		following.text.data = '1.' + following.text.data.slice(
			String(following.number).length + 1);
		renumber(after);
	}
}

// Enter in a list starts the next item; on an empty item it ends the list.
function listEnter(block) {
	var info = listInfo(block);
	run(function () {
		if (info.empty) {
			removeMarker(block);
			window.getSelection().collapse(block, 0);
			return;
		}
		document.execCommand('insertParagraph');
		var next = blockOf(window.getSelection().anchorNode);
		if (!next || listInfo(next))
			return;
		next.classList.remove('pb');
		addMarker(next, info.type === 'bullet' ? '\u2022'
			: (info.number + 1) + '.');
		window.getSelection().collapse(next, 2);
		renumber(next);
	});
}

// ---- the state at the caret, for the toolbar

// The first text inside a selection: it may start at the end of the text before.
function firstSelectedText(range) {
	var walker = document.createTreeWalker(editor, NodeFilter.SHOW_TEXT);
	var node;
	while ((node = walker.nextNode())) {
		if (!node.length || !range.intersectsNode(node)
				|| (node === range.startContainer
					&& range.startOffset === node.length)
				|| (node === range.endContainer && range.endOffset === 0))
			continue;
		return node;
	}
	return null;
}

function caretElement() {
	var selection = window.getSelection();
	if (!selection.rangeCount)
		return editor;
	var range = selection.getRangeAt(0);
	if (!range.collapsed) {
		var text = firstSelectedText(range);
		if (text)
			return text.parentNode;
	}
	var node = range.startContainer;
	if (node.nodeType === 1 && node.childNodes[range.startOffset])
		node = node.childNodes[range.startOffset];
	while (node.firstChild)
		node = node.firstChild;
	return node.nodeType === 1 && node.nodeName !== 'IMG'
		&& node.nodeName !== 'BR' ? node : node.parentNode;
}

function fontName(list) {
	var names = list.split(',').map(function (n) { return n.trim(); });
	var name = names[0];
	for (var i = 0; i + 1 < names.length; i++) {
		if (/^(serif|sans-serif|monospace)$/.test(names[i]))
			name = names[names.length - 1];
	}
	name = name.replace(/^["']|["']$/g, '');
	return /^(serif|sans-serif|monospace)$/.test(name) ? '' : name;
}

function hex(color) {
	var v = (color.match(/[\d.]+/g) || []).map(Number);
	if (v.length < 3 || v[3] === 0)
		return '';
	return '#' + v.slice(0, 3).map(function (c) {
		return (c < 16 ? '0' : '') + Math.round(c).toString(16);
	}).join('');
}

// The size in points of the text there; super- and subscript are drawn smaller
// than the size they have.
function sizeAt(element) {
	var script = scriptOf(element);
	if (script) {
		for (var node = element; node !== script.parentNode;
				node = node.parentNode) {
			if (node.hasAttribute('data-size'))
				return Number(node.getAttribute('data-size'));
		}
		element = script.parentNode;
	}
	var pixels = parseFloat(window.getComputedStyle(element).fontSize);
	return Math.round(pixels * 1.5) / 2;
}

function reportState() {
	stateScheduled = false;
	var element = caretElement();
	var style = window.getComputedStyle(element);
	var block = blockOf(element);
	var alignment = block ? window.getComputedStyle(block).textAlign : '';
	var highlight = '';
	for (var node = element; node && node !== editor; node = node.parentNode) {
		if (node.nodeName !== 'TD' && node.style.backgroundColor) {
			highlight = hex(node.style.backgroundColor);
			break;
		}
	}
	var list = listInfo(block);
	var ink = window.getComputedStyle(sheet).color;
	var flag = function (name) {
		return document.queryCommandState(name) ? 1 : 0;
	};
	var state = ['bold=' + flag('bold'), 'italic=' + flag('italic'),
		'underline=' + flag('underline'),
		'strikeThrough=' + flag('strikeThrough'),
		'superscript=' + flag('superscript'),
		'subscript=' + flag('subscript'),
		'align=' + (/center|right|justify/.exec(alignment) || ['left'])[0],
		'list=' + (list ? list.type : ''),
		'size=' + (pendingSize || sizeAt(element)),
		'undo=' + (at > 0 ? 1 : 0),
		'redo=' + (at < history.length - 1 ? 1 : 0),
		'color=' + (style.color === ink ? '' : hex(style.color)),
		'highlight=' + highlight,
		'font=' + fontName(style.fontFamily)].join(';');
	if (state !== lastState) {
		lastState = state;
		report('state', state);
	}
}

function scheduleState() {
	if (!stateScheduled) {
		stateScheduled = true;
		window.setTimeout(reportState, 60);
	}
}

document.addEventListener('selectionchange', scheduleState);

editor.addEventListener('input', function (event) {
	if (busy)
		return;
	if (pendingSize && applySize(pendingSize))
		normalize();
	record(/^(insertText|deleteContent)/.test(event.inputType || ''));
	changed();
	scheduleState();
});

editor.addEventListener('keydown', function (event) {
	if (readOnly)
		return;
	if (event.keyCode === 9 && !event.ctrlKey && !event.altKey) {
		event.preventDefault();
		if (!event.shiftKey)
			run(insertTab);
		return;
	}
	if (event.keyCode >= 33 && event.keyCode <= 40) {
		pendingSize = 0;	// the caret moves
		typed = 0;
	}
	if (event.keyCode === 13 && !event.shiftKey) {
		var item = blockOf(window.getSelection().anchorNode);
		if (window.getSelection().isCollapsed && listInfo(item)) {
			event.preventDefault();
			listEnter(item);
			return;
		}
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
	typed = 0;
});

// A click places the caret; with the command key, or while the document is read, it follows
// a link.
document.addEventListener('click', function (event) {
	var node = event.target;
	while (node && node !== editor) {
		if (node.tagName === 'A') {
			event.preventDefault();
			if (readOnly || event.ctrlKey || event.metaKey)
				report('link', node.getAttribute('href'));
			return;
		}
		node = node.parentNode;
	}
});

// Only plain text comes in from outside: other markup could not be saved.
editor.addEventListener('paste', function (event) {
	event.preventDefault();
	if (readOnly)
		return;
	var text = event.clipboardData.getData('text/plain');
	run(function () { insertPlainText(text); });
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
	history = [{ html: pack(editor.innerHTML), selection: saveSelection() }];
	at = 0;
	typed = 0;
	lastState = '';
	scheduleState();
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

// Character formats WebKit's editing commands know under the same name.
var FORMATS = ['bold', 'italic', 'underline', 'strikeThrough', 'superscript',
	'subscript', 'removeFormat'];

function format(command, argument) {
	document.execCommand('styleWithCSS', false, true);
	document.execCommand(command, false, argument);
}

window.inkwellCommand = function (name, argument) {
	if (readOnly && name !== 'selectAll')
		return;
	editor.focus();
	if (name === 'undo') {
		travel(-1);
		return;
	}
	if (name === 'redo') {
		travel(1);
		return;
	}
	if (name === 'selectAll') {
		document.execCommand('selectAll');
		return;
	}
	run(function () {
		if (name === 'bigger')
			setSize(selectionSize() + 1);
		else if (name === 'smaller')
			setSize(selectionSize() - 1);
		else if (name === 'size')
			setSize(Number(argument));
		else if (name === 'insert')
			insertPlainText(argument);
		else if (name === 'align')
			align(argument);
		else if (name === 'indent')
			indent(1);
		else if (name === 'outdent')
			indent(-1);
		else if (name === 'bullet' || name === 'number')
			toggleList(name);
		else if (name === 'font')
			format('fontName', argument);
		else if (name === 'color') {
			format('foreColor',
				argument || window.getComputedStyle(sheet).color);
		} else if (name === 'highlight')
			format('hiliteColor', argument || 'transparent');
		else if (FORMATS.indexOf(name) >= 0)
			format(name);
	});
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
	if (readOnly || !mark || mark.range.toString() !== mark.word)
		return;
	editor.focus();
	window.getSelection().removeAllRanges();
	window.getSelection().addRange(mark.range.cloneRange());
	document.execCommand('insertText', false, replacement);
	scheduleState();
};

// Read, nothing in the document can be changed and it has no spelling marks.
window.inkwellReadingChanged = function (reading) {
	readOnly = reading;
	editor.contentEditable = reading ? 'false' : 'true';
	if (reading) {
		marks = [];
		drawMarks();
	}
};

tell('inkwell-ready');
}());
