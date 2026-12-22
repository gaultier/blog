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

// The text around the first match, escaped, with each match highlighted.
function excerpt_html(text, regex) {
  regex.lastIndex = 0;
  const first = regex.exec(text);
  if (first === null) {
    return "";
  }
  const start = Math.max(0, first.index - excerpt_len_around);
  const end = Math.min(text.length, first.index + excerpt_len_around);
  return (start > 0 ? "..." : "") +
    highlight_html(text.slice(start, end), regex) +
    (end < text.length ? "..." : "");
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
    const excerpt = excerpt_html(text, regex);
    if (in_title || excerpt !== "") {
      items.push(
        `<li><a href="${escape_html(path)}">${highlight_html(title, regex)}</a>` +
          (excerpt === "" ? "" : `<p><small>${excerpt}</small></p>`) +
          "</li>",
      );
    }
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
dom_input.addEventListener("keydown", (e) => {
  if (e.key === "Escape") {
    dom_input.value = "";
    search_and_display_results();
  }
});
