// Searches kSearchIndex (search-index.js) as you type: every word must occur.
(function () {
	var box = document.getElementById('search');
	var list = document.getElementById('results');

	function find(words) {
		var found = [];
		kSearchIndex.forEach(function (entry) {
			var title = entry.title.toLowerCase();
			var text = entry.text.toLowerCase();
			var score = 0;
			var all = words.every(function (word) {
				if (title.indexOf(word) >= 0)
					score += 10;
				else if (text.indexOf(word) >= 0)
					score += 1;
				else
					return false;
				return true;
			});
			if (all)
				found.push({entry: entry, score: score});
		});
		return found.sort(function (a, b) { return b.score - a.score; });
	}

	function snippet(text, word) {
		var at = Math.max(0, text.toLowerCase().indexOf(word) - 40);
		return (at > 0 ? '…' : '') + text.substr(at, 120) + '…';
	}

	function show() {
		var words = box.value.toLowerCase().split(/\s+/).filter(Boolean);
		list.textContent = '';
		if (words.length === 0)
			return;
		var found = find(words);
		found.slice(0, 20).forEach(function (result) {
			var item = document.createElement('li');
			var link = document.createElement('a');
			link.href = result.entry.page;
			link.textContent = result.entry.title;
			item.appendChild(link);
			item.appendChild(document.createElement('br'));
			item.appendChild(document.createTextNode(
				snippet(result.entry.text, words[0])));
			list.appendChild(item);
		});
		if (found.length === 0) {
			var none = document.createElement('li');
			none.textContent = 'Nothing found.';
			list.appendChild(none);
		}
	}

	box.addEventListener('input', show);
	show();
})();
