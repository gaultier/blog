location.origin.includes("github") || (new EventSource("/blog/live-reload").onmessage = () => location.reload());

// The stored theme is applied by a script in the head, before the first paint.
const root = document.documentElement;
const darkLightModeButton = document.getElementById('dark-light-mode');
// With no theme chosen, the system's.
const isDark = () => (root.style.colorScheme ||
  (matchMedia('(prefers-color-scheme: dark)').matches ? 'dark' : 'light')) === 'dark';
// The emoji is what a click turns on; the label and state say the same to
// screen readers.
const showTheme = () => {
  darkLightModeButton.textContent = isDark() ? '🔆' : '🌙';
  darkLightModeButton.setAttribute('aria-pressed', String(isDark()));
};
showTheme();
darkLightModeButton.addEventListener('click', function(e) {
  e.preventDefault();

  root.style.colorScheme = isDark() ? 'light' : 'dark';
  showTheme();
  localStorage.setItem('colorScheme', root.style.colorScheme);
});

// A heading's `#` copies the link to its section, then goes there.
document.addEventListener('click', (e) => {
  const anchor = e.target.closest('.hash-anchor');
  if (anchor) {
    navigator.clipboard.writeText(anchor.href);
  }
});

document.querySelectorAll('.copy-code').forEach(el => {
  el.addEventListener('click', function(e){
    const codeBlock = el.closest('.code-block').querySelector('code');
    navigator.clipboard.writeText(codeBlock.innerText);
  });
});

// Search the articles' titles and text, from the index the generator writes.
// Code blocks are not in it.
const dom_input = document.getElementById("search");
const dom_status = document.getElementById("search-status");
const dom_pseudo_body = document.getElementById("pseudo-body");
const dom_search_matches = document.getElementById("search-matches");
const excerpt_len_around = 150;
const needle_len_min = 3;

// `[{path, title, text}]`, newest first, once loaded.
let articles = null;
let loading = null;

function load_articles() {
  loading ??= fetch("search.json")
    .then((r) => {
      if (!r.ok) {
        throw new Error(`search.json: ${r.status}`);
      }
      return r.json();
    })
    .then((json) => {
      articles = json;
    })
    .catch((e) => {
      console.error(e);
      dom_status.textContent = "Search is unavailable.";
      // Retry on the next try.
      loading = null;
    });
  return loading;
}

function escape_html(s) {
  return s.replace(/[&<>"']/g, (c) => `&#${c.charCodeAt(0)};`);
}

// `s` escaped, with each match highlighted.
function highlight_html(s, regex) {
  // From the start: `matchAll` begins at `lastIndex`.
  regex.lastIndex = 0;
  let html = "";
  let last = 0;
  for (const match of s.matchAll(regex)) {
    html += escape_html(s.slice(last, match.index));
    html += `<mark class="search-match">${escape_html(match[0])}</mark>`;
    last = match.index + match[0].length;
  }
  return html + escape_html(s.slice(last));
}

// The text around `first`, escaped, with each match highlighted.
function excerpt_html(text, first, regex) {
  const start = Math.max(0, first.index - excerpt_len_around);
  const end = Math.min(text.length, first.index + excerpt_len_around);
  return (start > 0 ? "..." : "") +
    highlight_html(text.slice(start, end), regex) +
    (end < text.length ? "..." : "");
}

const is_word_char = (c) => /[\p{L}\p{N}_]/u.test(c);
const words_around_max = 3;

// A text fragment, which scrolls to `match` in the page and highlights it.
// Browsers match whole words, so the words the match is part of; and a few
// words around, within its line, so that it is this occurrence and not an
// earlier one.
function text_fragment(text, match) {
  let start = match.index;
  let end = match.index + match[0].length;
  while (start > 0 && is_word_char(text[start - 1])) {
    start -= 1;
  }
  while (end < text.length && is_word_char(text[end])) {
    end += 1;
  }
  const line_start = text.lastIndexOf("\n", start - 1) + 1;
  const line_end = text.indexOf("\n", end) === -1 ? text.length : text.indexOf("\n", end);
  const words = (s) => s.split(/\s+/).filter((w) => w !== "");
  const prefix = words(text.slice(line_start, start)).slice(-words_around_max).join(" ");
  const suffix = words(text.slice(end, line_end)).slice(0, words_around_max).join(" ");

  // `-`, `,` and `&` are the syntax of the fragment.
  const encode = (s) => encodeURIComponent(s).replace(/-/g, "%2D");
  return "#:~:text=" +
    (prefix === "" ? "" : encode(prefix) + "-,") +
    encode(text.slice(start, end)) +
    (suffix === "" ? "" : ",-" + encode(suffix));
}

function search_and_display_results() {
  const needle = dom_input.value.trim();
  const searching = needle.length >= needle_len_min;
  dom_pseudo_body.hidden = searching;
  dom_search_matches.hidden = !searching;
  if (!searching) {
    dom_search_matches.replaceChildren();
    dom_status.textContent = "";
    return;
  }
  if (articles === null) {
    dom_status.textContent = "Loading search...";
    load_articles().then(search_and_display_results);
    return;
  }

  // Case-insensitive, on the text as it is: the match positions are its own.
  const regex = new RegExp(needle.replace(/[.*+?^${}()|[\]\\]/g, "\\$&"), "giu");
  const items = [];
  for (const { path, title, text } of articles) {
    regex.lastIndex = 0;
    const in_title = regex.test(title);
    regex.lastIndex = 0;
    const first = regex.exec(text);
    if (!in_title && first === null) {
      continue;
    }
    // Straight to the first match in the text, if there is one.
    const href = path + (first === null ? "" : text_fragment(text, first));
    items.push(
      `<li><a href="${escape_html(href)}">${highlight_html(title, regex)}</a>` +
        (first === null ? "" : `<p><small>${excerpt_html(text, first, regex)}</small></p>`) +
        "</li>",
    );
  }

  dom_search_matches.innerHTML =
    "<h2>Search results</h2>" +
    (items.length > 0
      ? `<ul>${items.join("")}</ul>`
      : "<p>No results found (code blocks are not searched).</p>");
  dom_status.textContent =
    items.length === 1 ? "1 result" : `${items.length} results`;
}

dom_input.addEventListener("focus", load_articles);
dom_input.addEventListener("input", search_and_display_results);
function clear_search() {
  dom_input.value = "";
  search_and_display_results();
}

dom_input.addEventListener("keydown", (e) => {
  if (e.key === "Escape") {
    clear_search();
  }
});
// `/` goes to the search box, unless it is typed into a field.
document.addEventListener("keydown", (e) => {
  if (e.key !== "/" || e.ctrlKey || e.metaKey || e.altKey) {
    return;
  }
  const target = e.target;
  if (
    target instanceof HTMLInputElement ||
    target instanceof HTMLTextAreaElement ||
    target instanceof HTMLSelectElement ||
    target.isContentEditable
  ) {
    return;
  }
  e.preventDefault();
  dom_input.focus();
  dom_input.select();
});

document.getElementById("search-clear").addEventListener("click", () => {
  clear_search();
  dom_input.focus();
});
