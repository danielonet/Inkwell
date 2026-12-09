/*
 * The button in the top right corner of a document's page: a pencil while the document is
 * read, an eye while it is edited. The application calls inkwellReading(); a click asks it
 * for the other way by setting document.title:
 *   "inkwell-reading:<n>:edit"  show the editor and the bars again
 *   "inkwell-reading:<n>:read"  show only the document, read-only
 * A page that changes with it sets window.inkwellReadingChanged(reading).
 */
(function () {
'use strict';

var PENCIL = '<svg viewBox="0 0 16 16" aria-hidden="true">'
	+ '<path d="M11 2.2l2.8 2.8-8.3 8.3-3.6.8.8-3.6z"/>'
	+ '<path d="M9.4 3.8l2.8 2.8"/></svg>';
var EYE = '<svg viewBox="0 0 16 16" aria-hidden="true">'
	+ '<path d="M1.2 8c1.6-2.9 4-4.4 6.8-4.4s5.2 1.5 6.8 4.4c-1.6 2.9-4 4.4-6.8 4.4S2.8 10.9 1.2 8z"/>'
	+ '<circle class="pupil" cx="8" cy="8" r="2.1"/></svg>';

var root = document.documentElement;
var button = document.createElement('button');
var reading = false;
var requests = 0;

button.id = 'reading-button';
button.type = 'button';
button.hidden = true;
// Not in the body: the zoom of a Markdown preview must not change its size.
root.appendChild(button);

// The caret and the selection of the document stay where they are.
button.addEventListener('mousedown', function (event) {
	event.preventDefault();
});

button.addEventListener('click', function (event) {
	event.preventDefault();
	event.stopPropagation();
	document.title = 'inkwell-reading:' + (++requests) + ':' + (reading ? 'edit' : 'read');
});

// state: "read" or "edit", how the document is shown; anything else hides the button.
window.inkwellReading = function (state) {
	var shown = state === 'read' || state === 'edit';
	reading = state === 'read';
	root.classList.toggle('reading', reading);
	root.classList.toggle('reading-button', shown);
	button.hidden = !shown;
	button.innerHTML = reading ? PENCIL : EYE;
	button.title = reading ? 'Edit' : 'Read';
	button.setAttribute('aria-label', button.title);
	if (window.inkwellReadingChanged)
		window.inkwellReadingChanged(reading);
};

}());
