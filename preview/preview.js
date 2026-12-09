/*
 * The page behind Inkwell's Markdown preview. The application calls
 * inkwellUpdate(); the page talks back by setting document.title:
 *   "inkwell-ready"           the page can take content
 *   "inkwell-link:<n>:<url>"  a link was clicked
 *   "inkwell-copy:<n>:<text>" a code block's Copy button was clicked; the text
 *                             is percent-encoded, because a title loses line breaks
 * The pencil or eye in the corner is reading.js.
 */
'use strict';

(function () {

var content = document.getElementById('content');
var scripts = document.getElementsByTagName('script');
var home = scripts[scripts.length - 1].src.replace(/[^\/]*$/, '');
var clicks = 0;
var generation = 0;
var dark = false;
var mermaidState = null;	// null, 'loading', 'ready' or 'failed'
var waiting = [];
var diagrams = {};			// source -> drawn SVG, so typing doesn't flicker
var diagramCount = 0;

function slug(text) {
	return text.trim().toLowerCase().replace(/[^\w\u0080-￿\- ]/g, '')
		.replace(/ /g, '-');
}

function loadMermaid(then) {
	if (mermaidState === 'ready' || mermaidState === 'failed') {
		then();
		return;
	}
	waiting.push(then);
	if (mermaidState === 'loading')
		return;
	mermaidState = 'loading';
	// It is large, so only documents with diagrams pay for it.
	var script = document.createElement('script');
	function finish(state) {
		mermaidState = state;
		if (state === 'ready')
			configureMermaid();
		waiting.splice(0).forEach(function (f) { f(); });
	}
	script.onload = function () { finish('ready'); };
	script.onerror = function () { finish('failed'); };
	script.src = home + 'mermaid.min.js';
	document.body.appendChild(script);
}

function configureMermaid() {
	window.mermaid.initialize({
		startOnLoad: false,
		securityLevel: 'strict',
		theme: dark ? 'dark' : 'default'
	});
}

function showError(block, message) {
	var note = document.createElement('div');
	note.className = 'diagram-error';
	note.textContent = 'Diagram not drawn: ' + message;
	block.parentNode.insertBefore(note, block);
}

function showDiagram(block, svg) {
	var holder = document.createElement('div');
	holder.className = 'diagram';
	holder.innerHTML = svg;
	block.parentNode.replaceChild(holder, block);
}

// Mermaid can only draw one diagram at a time.
function drawDiagrams(blocks, mine) {
	var next = function (i) {
		if (i >= blocks.length || mine !== generation)
			return;
		var block = blocks[i];
		var source = block.textContent;
		if (diagrams[source]) {
			showDiagram(block, diagrams[source]);
			next(i + 1);
			return;
		}
		var id = 'diagram' + (++diagramCount);
		Promise.resolve().then(function () {
			return window.mermaid.render(id, source);
		}).then(function (result) {
			diagrams[source] = result.svg;
			if (mine === generation)
				showDiagram(block, result.svg);
		}).catch(function (error) {
			var leftover = document.getElementById('d' + id);
			if (leftover)
				leftover.remove();
			if (mine === generation)
				showError(block, String(error.message || error).split('\n')[0]);
		}).then(function () { next(i + 1); });
	};
	next(0);
}

// A Copy button in the corner of a code block, shown while the pointer is over it. The
// page can't reach the clipboard itself, so the application is asked to.
function addCopyButton(code) {
	var block = code.parentNode;
	if (code.classList.contains('language-mermaid') || !block.parentNode)
		return;
	var wrapper = document.createElement('div');
	wrapper.className = 'code-block';
	block.parentNode.insertBefore(wrapper, block);
	wrapper.appendChild(block);

	var button = document.createElement('button');
	button.className = 'copy-button';
	button.type = 'button';
	button.textContent = 'Copy';
	button.addEventListener('click', function (event) {
		event.preventDefault();
		document.title = 'inkwell-copy:' + (++clicks) + ':'
			+ encodeURIComponent(code.textContent);
		button.textContent = 'Copied';
		setTimeout(function () { button.textContent = 'Copy'; }, 1500);
	});
	wrapper.appendChild(button);
}

// colors: "background text link quote panel line dark"; zoom: percent
window.inkwellUpdate = function (html, base, colors, zoom) {
	var mine = ++generation;
	var c = colors.split(' ');
	var root = document.documentElement;
	['--bg', '--text', '--link', '--quote', '--panel', '--line']
		.forEach(function (name, i) { root.style.setProperty(name, c[i]); });
	if (dark !== (c[6] === '1')) {
		dark = c[6] === '1';
		diagrams = {};
		if (mermaidState === 'ready')
			configureMermaid();
	}
	root.classList.toggle('dark', dark);
	document.body.style.zoom = String((parseInt(zoom, 10) || 100) / 100);

	// Parse into an inert document so pictures load only once, from the
	// right folder.
	var parsed = new DOMParser().parseFromString(html, 'text/html');
	parsed.querySelectorAll('img').forEach(function (image) {
		var src = image.getAttribute('src') || '';
		if (!/^[a-z][a-z0-9+.\-]*:/i.test(src))
			image.setAttribute('src', new URL(src, base).href);
	});
	var used = {};
	parsed.querySelectorAll('h1, h2, h3, h4, h5, h6').forEach(function (h) {
		var id = slug(h.textContent);
		var n = used[id] || 0;
		used[id] = n + 1;
		h.id = n ? id + '-' + n : id;
	});

	var position = window.scrollY;
	content.innerHTML = parsed.body.innerHTML;
	window.scrollTo(0, position);

	var found = [];
	content.querySelectorAll('pre > code').forEach(function (code) {
		if (code.classList.contains('language-mermaid')) {
			var block = code.parentNode;
			if (diagrams[code.textContent])
				showDiagram(block, diagrams[code.textContent]);
			else
				found.push(block);
		} else if (/\blanguage-/.test(code.className) && window.hljs) {
			var language = code.className.replace(/.*\blanguage-(\S+).*/, '$1');
			if (window.hljs.getLanguage(language))
				window.hljs.highlightElement(code);
		}
	});
	content.querySelectorAll('pre > code').forEach(addCopyButton);
	if (found.length) {
		loadMermaid(function () {
			if (mermaidState === 'ready')
				drawDiagrams(found, mine);
			else
				showError(found[0], 'mermaid.min.js could not be loaded');
		});
	}
};

// The view never navigates itself; the application decides what a link does.
function followLink(event) {
	var link = event.target.closest ? event.target.closest('a') : null;
	if (!link)
		return;
	event.preventDefault();
	if (event.type !== 'click')
		return;
	var url = link.getAttribute('href') || link.getAttribute('xlink:href') || '';
	if (url.charAt(0) === '#') {
		var target = document.getElementById(decodeURIComponent(url.slice(1)));
		if (target)
			target.scrollIntoView();
	} else if (url)
		document.title = 'inkwell-link:' + (++clicks) + ':' + url;
}

document.addEventListener('click', followLink);
document.addEventListener('auxclick', followLink);
document.addEventListener('dragstart', function (e) { e.preventDefault(); });
document.addEventListener('dragover', function (e) { e.preventDefault(); });
document.addEventListener('drop', function (e) { e.preventDefault(); });

document.title = 'inkwell-ready';

})();
