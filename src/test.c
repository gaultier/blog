#pragma once

#ifdef WITH_TESTS

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <signal.h>
#include <sys/wait.h>

// The test suite. Included by `main.c` last, so a test reaches everything. One
// test is one function; each gets the two arenas back as they were.

static Arena *test_arena = NULL;
static Arena *test_scratch = NULL;

__attribute__((warn_unused_result)) static bool test_contains(Bytes haystack,
                                                              Bytes needle) {
  return bytes_find(haystack, needle, FindOptionsIndexAtNeedleStart).found;
}

// `md_body_append` into a fresh buffer, as for `index.md`.
__attribute__((warn_unused_result)) static Error test_render_md(Bytes md,
                                                                Bytes *dst) {
  Sb sb = sb_make(test_arena, 1024);
  const Error err = md_body_append(md, S("test.md"), false, &sb, test_scratch,
                                   NULL, NULL, NULL);
  *dst = sb_bytes(&sb);
  return err;
}

__attribute__((warn_unused_result)) static Bytes test_render_md_ok(Bytes md) {
  Bytes res = {0};
  assert(ErrKindNone == test_render_md(md, &res).kind);
  return res;
}

__attribute__((warn_unused_result)) static Error test_lint_md(Bytes md) {
  MdDoc doc = {0};
  Error err = md_parse(md, test_scratch, &doc);
  assert(ErrKindNone == err.kind);
  Titles titles = titles_make(test_scratch);
  err = md_scan(doc.root, S("test.md"), true, &titles, test_scratch);
  md_close(&doc);
  return err;
}

__attribute__((warn_unused_result)) static Title test_title(Bytes text,
                                                            u8 depth) {
  const Bytes slug = html_slug(text, test_arena);
  return (Title){.text = text, .depth = depth, .slug = slug, .base_slug = slug};
}

__attribute__((warn_unused_result)) static Bytes test_render_toc(Title *titles,
                                                                 usize len) {
  Sb sb = sb_make(test_arena, 64);
  const Titles t = {.data = titles, .len = len};
  md_render_toc(&sb, &t);
  return sb_bytes(&sb);
}

// Built the way `md_render_article` builds one, with the real conversions.
__attribute__((warn_unused_result)) static Article
test_article(Bytes html, Bytes title_md, Bytes created, Bytes modified) {
  Bytes md_path = {0};
  assert(ErrKindNone ==
         path_with_ext(html, S("md"), PATH_SEPARATOR_UNIX, &md_path, test_arena)
             .kind);

  Article a = {
      .git_stat =
          {
              .creation_date = created,
              .modification_date = modified,
              .path_from_git_root = md_path,
          },
      .html_path = html,
  };
  MdTitle title = {0};
  assert(ErrKindNone ==
         md_title_render(title_md, test_arena, test_scratch, &title).kind);
  a.html_title = title.html;
  a.text_title = title.text;
  return a;
}

// A new directory under /tmp. The name lives as long as `test_arena`.
__attribute__((warn_unused_result)) static Bytes test_temp_dir(void) {
  char *const dir = bytes_to_cstr(S("/tmp/blog_test_XXXXXX"), test_arena);
  assert(mkdtemp(dir));
  return bytes_from_cstr(dir);
}

// `dir/name`, in `test_arena`.
__attribute__((warn_unused_result)) static Bytes test_path_join(Bytes dir,
                                                                Bytes name) {
  Sb sb = sb_make(test_arena, dir.len + 1 + name.len);
  sb_append(&sb, dir);
  sb_append_byte(&sb, '/');
  sb_append(&sb, name);
  return sb_bytes(&sb);
}

// The current directory, in `test_arena`.
__attribute__((warn_unused_result)) static Bytes test_cwd(void) {
  char *const buf = arena_alloc(test_arena, 1, 1, 4096);
  assert(getcwd(buf, 4096));
  return bytes_from_cstr(buf);
}

static void test_chdir(Bytes dir) {
  assert(0 == chdir(bytes_to_cstr(dir, test_scratch)));
}

static void test_unlink(Bytes path) {
  assert(0 == unlink(bytes_to_cstr(path, test_scratch)));
}

// A file of `content`, as raw bytes: no image header goes through a string.
static void test_write_raw(Bytes path, Bytes content) {
  const int fd = open(bytes_to_cstr(path, test_scratch),
                      O_WRONLY | O_CREAT | O_TRUNC, 0600);
  assert(fd >= 0);
  assert((ssize_t)content.len == write(fd, content.data, content.len));
  assert(0 == close(fd));
}

// Every `<ul>` and `<li>` is closed, in order.
static void test_assert_tags_balanced(Bytes html) {
  u8 stack[256] = {0};
  usize len = 0;
  for (usize i = 0; i < html.len; i++) {
    const Bytes rest = bytes_subslice(html, i, html.len);
    if (bytes_starts_with(rest, S("<ul>"))) {
      assert(len < sizeof(stack));
      stack[len++] = 'u';
    } else if (bytes_starts_with(rest, S("<li>"))) {
      assert(len < sizeof(stack));
      stack[len++] = 'l';
    } else if (bytes_starts_with(rest, S("</ul>"))) {
      assert(len > 0 && 'u' == stack[len - 1]);
      len -= 1;
    } else if (bytes_starts_with(rest, S("</li>"))) {
      assert(len > 0 && 'l' == stack[len - 1]);
      len -= 1;
    }
  }
  assert(0 == len);
}

// Run `fn` in a child, and check that an assertion killed it.
static void test_expect_crash(void (*fn)(void)) {
  // Nothing buffered gets printed twice.
  fflush(stdout);
  fflush(stderr);
  const pid_t pid = fork();
  assert(pid >= 0);
  if (0 == pid) {
    // The trap is expected: keep its message out of the output.
    assert(NULL != freopen("/dev/null", "w", stderr));
    fn();
    _exit(0);
  }
  i32 status = 0;
  assert(pid == waitpid(pid, &status, 0));
  assert(WIFSIGNALED(status) ||
         (WIFEXITED(status) && 0 != WEXITSTATUS(status)));
}

// ---------- Tests ----------

static void test_md_arena_realloc(void) {
  // Grown in place when last, moved with its content otherwise.
  const Arena saved = *test_scratch;
  md_arena = test_scratch;

  u8 *const a = md_arena_calloc(1, 16);
  assert(a);
  for (usize i = 0; i < 16; i++) {
    assert(0 == a[i]);
    a[i] = (u8)i;
  }
  u8 *const b = md_arena_realloc(a, 4096);
  assert(b == a);
  u8 *const c = md_arena_calloc(3, 5);
  assert(c);
  u8 *const d = md_arena_realloc(b, 8192);
  assert(d != b);
  for (usize i = 0; i < 16; i++) {
    assert(i == d[i]);
  }
  // Shrinking keeps the allocation.
  assert(d == md_arena_realloc(d, 1));
  md_arena_free(d);

  md_arena = NULL;
  *test_scratch = saved;
}

static void test_html_slug(void) {
  assert(bytes_eq(html_slug(S("Hello, World!"), test_arena), S("hello-world")));
  assert(bytes_eq(html_slug(S("C++ & C#"), test_arena), S("cplusplus-csharp")));
  assert(bytes_eq(html_slug(S("--a  b--"), test_arena), S("a-b")));
  assert(bytes_eq(html_slug(S("caf\xc3\xa9 au lait"), test_arena),
                  S("caf-au-lait")));
  assert(bytes_eq(html_slug(S(""), test_arena), S("")));
  // One `-` per character, not per byte, and none for a malformed byte run.
  assert(bytes_eq(html_slug(S("a\xf0\x9f\x98\x80"
                              "b"),
                            test_arena),
                  S("a-b")));
  assert(bytes_eq(html_slug(S("a\xff\xfe"
                              "b"),
                            test_arena),
                  S("a-b")));
}

static void test_spelling_sees_characters_around_words(void) {
  // A letter of another script makes the word longer: not a match.
  assert(0 == md_lint_spelling(S("caf\xc3\xa9KB")).len);
  assert(0 == md_lint_spelling(S("KB\xc3\xa9t\xc3\xa9")).len);
  // Punctuation, emoji and malformed bytes do not.
  assert(bytes_eq(md_lint_spelling(S("\xe2\x80\x9cKB\xe2\x80\x9d")), S("KB")));
  assert(bytes_eq(md_lint_spelling(S("\xf0\x9f\x98\x80KB")), S("KB")));
  assert(bytes_eq(md_lint_spelling(S("\xffKB\xc3")), S("KB")));
}

// Large worst cases, so that anything quadratic would not finish: a slug of
// emoji, and text full of spelling candidates between letters of another
// script.
static void test_utf8_walks_are_linear(void) {
  const usize len = 2 * MiB;
  u8 *const buf = arena_alloc(test_arena, 1, 1, len);
  assert(buf);
  const Bytes s = bytes_make(buf, len);

  for (usize i = 0; i + 4 <= len; i += 4) {
    memcpy(buf + i, "\xf0\x9f\x98\x80", 4);
  }
  assert(0 == html_slug(s, test_arena).len);

  for (usize i = 0; i + 4 <= len; i += 4) {
    memcpy(buf + i, "\xc3\xa9KB", 4);
  }
  assert(0 == md_lint_spelling(s).len);

  memset(buf, 'a', len);
  Bytes id = {0};
  assert(ErrKindNone == md_footnote_identifier(s, test_arena, &id).kind);
  assert(len == id.len);
}

static void test_footnote_identifier_is_ascii_lowercase(void) {
  Bytes id = {0};
  assert(ErrKindNone ==
         md_footnote_identifier(S("  Foo \t BAR "), test_arena, &id).kind);
  assert(bytes_eq(id, S("foo bar")));
  assert(ErrKindNone !=
         md_footnote_identifier(S("caf\xc3\xa9"), test_arena, &id).kind);
}

static void test_feed_titles_are_plain_text_escaped_once(void) {
  Article articles[] = {
      test_article(S("quotes.html"), S("Perhaps Rust needs \"defer\""),
                   S("2024-01-01T00:00:00+00:00"),
                   S("2024-01-02T00:00:00+00:00")),
      test_article(S("code.html"), S("In Rust, `let _ = ...` is special"),
                   S("2024-01-03T00:00:00+00:00"),
                   S("2024-01-04T00:00:00+00:00")),
  };
  Bytes xml = {0};
  assert(ErrKindNone ==
         rss_build(articles, ARRAY_LEN(articles), test_arena, &xml).kind);

  // Escaped exactly once. `&amp;quot;` was the double escaped output.
  assert(test_contains(
      xml, S("<title>Perhaps Rust needs &quot;defer&quot;</title>")));
  assert(!test_contains(xml, S("&amp;quot;")));
  // An Atom title is `type="text"`: no markup.
  assert(
      test_contains(xml, S("<title>In Rust, let _ = ... is special</title>")));
  assert(!test_contains(xml, S("&lt;code&gt;")));
}

static void test_toc_escapes_heading_text(void) {
  Title titles[] = {test_title(S("Light & Dark mode"), 2)};
  const Bytes html = test_render_toc(titles, ARRAY_LEN(titles));
  assert(test_contains(html, S("Light &amp; Dark mode")));
  assert(!test_contains(html, S("Light & Dark mode")));
}

static void test_the_document_title_is_escaped_plain_text(void) {
  // What `md_render_article` writes into `<head><title>`.
  const Bytes cases[][2] = {
      // No markdown in a browser tab, and no unescaped `&`.
      {S_INIT("In Rust, `let _ = ...` is special"),
       S_INIT("In Rust, let _ = ... is special")},
      {S_INIT("Tom & Jerry"), S_INIT("Tom &amp; Jerry")},
  };
  for (usize i = 0; i < ARRAY_LEN(cases); i++) {
    MdTitle title = {0};
    assert(ErrKindNone ==
           md_title_render(cases[i][0], test_arena, test_scratch, &title).kind);
    assert(bytes_eq(html_escape(title.text, false, test_arena), cases[i][1]));
  }
}

static void test_strikethrough_survives_flattening_to_text(void) {
  MdTitle title = {0};
  assert(ErrKindNone ==
         md_title_render(S("Making my blog ~11~ 33 times faster"), test_arena,
                         test_scratch, &title)
             .kind);
  assert(bytes_eq(title.text, S("Making my blog ~11~ 33 times faster")));
}

static void test_task_list_markers_are_dropped(void) {
  assert(bytes_eq(test_render_md_ok(S("- [ ] todo\n- [x] done\n")),
                  S("<ul>\n<li>todo</li>\n<li>done</li>\n</ul>\n")));
}

static void test_a_footnote_reference_gets_the_id_of_its_definition(void) {
  // Labels are matched with Unicode case folding: `ß` and `SS`.
  const Bytes html = test_render_md_ok(S("x[^Stra\xc3\x9f"
                                         "e]\n\n[^STRASSE]: def\n"));
  assert(test_contains(html, S("href=\"#fn-strasse\"")));
  assert(test_contains(html, S("<li id=\"fn-strasse\">")));
  // The reference shows its label as written.
  assert(test_contains(html, S(">Stra\xc3\x9f"
                               "e</a></sup>")));
}

static void
test_heading_lint_requires_headings_to_nest_one_level_at_a_time(void) {
  // The `<h1>` comes from the `Title:` metadata.
  assert(ErrKindNone != test_lint_md(S("# Not allowed\n")).kind);
  assert(ErrKindNone != test_lint_md(S("## Two\n\n#### Four\n")).kind);
  // The first heading is one level below the title.
  assert(ErrKindNone != test_lint_md(S("### Three first\n")).kind);
  assert(ErrKindNone ==
         test_lint_md(S("## Two\n\n### Three\n\n#### Four\n")).kind);
  // Coming back up may skip levels.
  assert(ErrKindNone ==
         test_lint_md(S("## Two\n\n### Three\n\n#### Four\n\n## Two again\n"))
             .kind);
}

static void test_toc_survives_headings_that_do_not_nest(void) {
  // `md_scan` rejects these; the renderer still must not misnest.
  Title deep_first[] = {test_title(S("Deep first"), 2),
                        test_title(S("Shallow after"), 1)};
  test_assert_tags_balanced(test_render_toc(deep_first, 2));

  // A skipped level does not open a `<ul>` outside of any `<li>`.
  Title skipped[] = {test_title(S("Two"), 2), test_title(S("Four"), 4)};
  Bytes html = test_render_toc(skipped, 2);
  test_assert_tags_balanced(html);
  assert(!test_contains(html, S("<ul>\n<ul>")));

  Title down_up[] = {test_title(S("A"), 2), test_title(S("B"), 5),
                     test_title(S("C"), 2)};
  test_assert_tags_balanced(test_render_toc(down_up, 3));

  Title ordinary[] = {test_title(S("A"), 2), test_title(S("B"), 3),
                      test_title(S("C"), 3), test_title(S("D"), 2)};
  html = test_render_toc(ordinary, 4);
  test_assert_tags_balanced(html);
  assert(test_contains(html, S("<ul>")));
}

static void test_an_empty_toc_renders_nothing(void) {
  assert(0 == test_render_toc(NULL, 0).len);
}

static void test_the_feed_updated_is_the_latest_modification(void) {
  Article articles[] = {
      // Published first, edited last.
      test_article(S("old.html"), S("Old"), S("2024-01-01T00:00:00+00:00"),
                   S("2026-06-01T00:00:00+00:00")),
      // Published last, edited long ago.
      test_article(S("new.html"), S("New"), S("2025-01-01T00:00:00+00:00"),
                   S("2025-01-02T00:00:00+00:00")),
  };
  Bytes xml = {0};
  assert(ErrKindNone ==
         rss_build(articles, ARRAY_LEN(articles), test_arena, &xml).kind);

  Bytes rest = xml;
  Bytes line = {0};
  bool found = false;
  for (usize i = 0; i < xml.len && !found; i++) {
    assert(bytes_next_line(&rest, &line));
    found = bytes_starts_with(line, S("<updated>"));
  }
  assert(found);
  assert(bytes_eq(line, S("<updated>2026-06-01T00:00:00+00:00</updated>")));
}

__attribute__((warn_unused_result)) static bool test_git_stats_eq(GitStats a,
                                                                  GitStats b) {
  if (a.len != b.len) {
    return false;
  }
  for (usize i = 0; i < a.len; i++) {
    if (!bytes_eq(a.data[i].path_from_git_root, b.data[i].path_from_git_root) ||
        !bytes_eq(a.data[i].creation_date, b.data[i].creation_date) ||
        !bytes_eq(a.data[i].modification_date, b.data[i].modification_date)) {
      return false;
    }
  }
  return true;
}

// Commit by commit, a history with every kind of change.
static const Bytes TEST_GIT_COMMITS[] = {
    S_INIT("'2024-01-01T00:00:00+00:00'\n\nA\ta.md\nA\tgone.md\n"),
    S_INIT("'2024-02-01T00:00:00+00:00'\n\nM\ta.md\nA\told.md\n"),
    S_INIT("'2024-03-01T00:00:00+00:00'\n\nD\tgone.md\n"),
    S_INIT("'2024-04-01T00:00:00+00:00'\n\nR100\told.md\tnew.md\nA\tc.md\n"),
    S_INIT("'2024-05-01T00:00:00+00:00'\n\nM\tc.md\n"),
};

static void test_git_apply_log_since_any_commit_is_the_full_log(void) {
  Sb full_log = sb_make(test_arena, 1024);
  for (usize i = 0; i < ARRAY_LEN(TEST_GIT_COMMITS); i++) {
    sb_append(&full_log, TEST_GIT_COMMITS[i]);
  }
  GitStats full = {0};
  assert(ErrKindNone ==
         git_parse_log(sb_bytes(&full_log), test_arena, &full).kind);
  assert(3 == full.len);

  // A cache at each commit, then the log of the commits after it.
  for (usize split = 0; split <= ARRAY_LEN(TEST_GIT_COMMITS); split++) {
    Sb before = sb_make(test_arena, 1024);
    Sb after = sb_make(test_arena, 1024);
    for (usize i = 0; i < ARRAY_LEN(TEST_GIT_COMMITS); i++) {
      sb_append(i < split ? &before : &after, TEST_GIT_COMMITS[i]);
    }
    GitStats base = {0};
    assert(ErrKindNone ==
           git_parse_log(sb_bytes(&before), test_arena, &base).kind);
    GitStats res = {0};
    assert(ErrKindNone ==
           git_apply_log(base, sb_bytes(&after), test_arena, &res).kind);
    assert(test_git_stats_eq(full, res));
  }
}

static void test_git_is_commit_id(void) {
  assert(git_is_commit_id(S("829dda3a375670b6375ff17cb4bcc2f96a4db293")));
  assert(git_is_commit_id(
      S("0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef")));
  assert(!git_is_commit_id(S("829dda3a")));
  assert(!git_is_commit_id(S("829DDA3A375670B6375FF17CB4BCC2F96A4DB293")));
  assert(!git_is_commit_id(S("829dda3a375670b6375ff17cb4bcc2f96a4db29g")));
  assert(!git_is_commit_id(S("HEAD")));
  assert(!git_is_commit_id((Bytes){0}));
}

static void test_git_cache_round_trips(void) {
  Sb log = sb_make(test_arena, 1024);
  for (usize i = 0; i < ARRAY_LEN(TEST_GIT_COMMITS); i++) {
    sb_append(&log, TEST_GIT_COMMITS[i]);
  }
  GitStats stats = {0};
  assert(ErrKindNone == git_parse_log(sb_bytes(&log), test_arena, &stats).kind);
  const Bytes head = S("829dda3a375670b6375ff17cb4bcc2f96a4db293");

  const Bytes data = git_cache_serialize(head, stats, test_arena);
  assert(bytes_eq(data, S("blog-git-cache 1\n"
                          "829dda3a375670b6375ff17cb4bcc2f96a4db293\n"
                          "2024-01-01T00:00:00+00:00\t2024-02-01T00:00:00+"
                          "00:00\ta.md\n"
                          "2024-04-01T00:00:00+00:00\t2024-05-01T00:00:00+"
                          "00:00\tc.md\n"
                          "2024-02-01T00:00:00+00:00\t2024-04-01T00:00:00+"
                          "00:00\tnew.md\n")));

  Bytes parsed_head = {0};
  GitStats parsed = {0};
  assert(git_cache_parse(data, test_arena, &parsed_head, &parsed));
  assert(bytes_eq(head, parsed_head));
  assert(test_git_stats_eq(stats, parsed));

  // No article yet.
  assert(git_cache_parse(git_cache_serialize(head, (GitStats){0}, test_arena),
                         test_arena, &parsed_head, &parsed));
  assert(0 == parsed.len);
}

static void test_git_cache_rejects_what_it_did_not_write(void) {
  static const Bytes invalid[] = {
      S_INIT(""),
      S_INIT("blog-git-cache 2\n829dda3a375670b6375ff17cb4bcc2f96a4db293\n"),
      S_INIT("blog-git-cache 1\n"),
      S_INIT("blog-git-cache 1\nHEAD\n"),
      // Two fields, a path that is no article, dates the wrong way around.
      S_INIT("blog-git-cache 1\n829dda3a375670b6375ff17cb4bcc2f96a4db293\n"
             "2024-01-01T00:00:00+00:00\ta.md\n"),
      S_INIT("blog-git-cache 1\n829dda3a375670b6375ff17cb4bcc2f96a4db293\n"
             "2024-01-01T00:00:00+00:00\t2024-01-01T00:00:00+00:00\ta.txt\n"),
      S_INIT("blog-git-cache 1\n829dda3a375670b6375ff17cb4bcc2f96a4db293\n"
             "2024-02-01T00:00:00+00:00\t2024-01-01T00:00:00+00:00\ta.md\n"),
      // Out of order, and twice the same path.
      S_INIT("blog-git-cache 1\n829dda3a375670b6375ff17cb4bcc2f96a4db293\n"
             "2024-01-01T00:00:00+00:00\t2024-01-01T00:00:00+00:00\tb.md\n"
             "2024-01-01T00:00:00+00:00\t2024-01-01T00:00:00+00:00\ta.md\n"),
      S_INIT("blog-git-cache 1\n829dda3a375670b6375ff17cb4bcc2f96a4db293\n"
             "2024-01-01T00:00:00+00:00\t2024-01-01T00:00:00+00:00\ta.md\n"
             "2024-01-01T00:00:00+00:00\t2024-01-01T00:00:00+00:00\ta.md\n"),
  };
  for (usize i = 0; i < ARRAY_LEN(invalid); i++) {
    Bytes head = {0};
    GitStats stats = {0};
    assert(!git_cache_parse(invalid[i], test_arena, &head, &stats));
  }
}

static void test_git_log_argv(void) {
  const Bytes since = S("1111111111111111111111111111111111111111");
  const Bytes head = S("2222222222222222222222222222222222222222");

  char **argv = git_log_argv(since, head, test_arena);
  usize argc = 0;
  for (; argc < 16 && argv[argc]; argc++) {
  }
  assert(ARRAY_LEN(GIT_LOG_ARGV) == argc);
  assert(bytes_eq(bytes_from_cstr(argv[1]), S("log")));
  assert(bytes_eq(bytes_from_cstr(argv[argc - 2]),
                  S("1111111111111111111111111111111111111111.."
                    "2222222222222222222222222222222222222222")));
  assert(bytes_eq(bytes_from_cstr(argv[argc - 1]), S("*.md")));

  argv = git_log_argv((Bytes){0}, head, test_arena);
  assert(bytes_eq(bytes_from_cstr(argv[argc - 2]),
                  S("2222222222222222222222222222222222222222")));
  assert(NULL == argv[argc]);
}

static void test_git_stats_are_sorted_by_path(void) {
  const Bytes log = S("'2024-01-01T00:00:00+00:00'\n"
                      "\n"
                      "A\tc.md\n"
                      "A\ta.md\n"
                      "A\tb.md\n");
  GitStats stats = {0};
  assert(ErrKindNone == git_parse_log(log, test_arena, &stats).kind);
  assert(3 == stats.len);
  assert(bytes_eq(stats.data[0].path_from_git_root, S("a.md")));
  assert(bytes_eq(stats.data[1].path_from_git_root, S("b.md")));
  assert(bytes_eq(stats.data[2].path_from_git_root, S("c.md")));
}

static void test_a_heading_with_inline_markup_renders(void) {
  assert(test_contains(test_render_md_ok(S("# Using `foo` here\n")),
                       S("<code>foo</code>")));
}

static void test_footnotes_keep_their_labels_and_source_order(void) {
  // Not renumbered, and the definitions stay in source order.
  const Bytes html = test_render_md_ok(S("x[^b] y[^a]\n\n[^a]: A\n[^b]: B\n"));
  assert(test_contains(
      html, S("<a href=\"#fn-b\" id=\"fnref-b\" data-footnote-ref>b</a>")));
  assert(test_contains(
      html, S("<a href=\"#fn-a\" id=\"fnref-a\" data-footnote-ref>a</a>")));
  const Find a =
      bytes_find(html, S("<li id=\"fn-a\">"), FindOptionsIndexAtNeedleStart);
  const Find b =
      bytes_find(html, S("<li id=\"fn-b\">"), FindOptionsIndexAtNeedleStart);
  assert(a.found && b.found);

  // The label is text.
  const Bytes escaped = test_render_md_ok(S("x[^a<b]\n\n[^a<b]: A\n"));
  assert(test_contains(escaped, S("data-footnote-ref>a&lt;b</a>")));
  assert(a.idx < b.idx);
}

static void test_unsupported_nodes_are_reported_not_panicked_on(void) {
  // A hard line break.
  Bytes html = {0};
  assert(ErrKindNone != test_render_md(S("one  \ntwo\n"), &html).kind);

  // A link reference definition is resolved into plain links.
  assert(bytes_eq(test_render_md_ok(S("[ref]: /blog/somewhere\n")), S("")));
  assert(bytes_eq(test_render_md_ok(S("[x][ref]\n\n[ref]: /blog/somewhere\n")),
                  S("<p><a href=\"/blog/somewhere\">x</a></p>\n")));
}

static void test_the_metadata_delimiter_is_a_line_of_its_own(void) {
  Bytes body = {0};
  assert(md_strip_metadata(S("Title: A\nTags: b\n---\n\nBody\n"), &body));
  assert(bytes_eq(body, S("\nBody\n")));

  // A `---` in the title is not it.
  assert(md_strip_metadata(S("Title: A --- B\nTags: c\n---\n\nBody\n"), &body));
  assert(bytes_eq(body, S("\nBody\n")));

  // No delimiter is reported, not guessed at.
  assert(!md_strip_metadata(S("Title: A\nTags: b\n\nBody\n"), &body));
}

static void test_metadata_is_parsed_and_trimmed(void) {
  Metadata m = {0};
  assert(ErrKindNone ==
         md_parse_metadata(S("Title:  A title \r\nTags: Go,C ,  Rust \n"),
                           test_arena, &m)
             .kind);
  assert(bytes_eq(m.title, S("A title")));
  // Only `, ` separates, and each tag is trimmed.
  assert(2 == m.tags_len);
  assert(bytes_eq(m.tags[0], S("Go,C")));
  assert(bytes_eq(m.tags[1], S("Rust")));

  assert(ErrKindNone !=
         md_parse_metadata(S("Titl: A\nTags: b\n"), test_arena, &m).kind);
  assert(ErrKindNone !=
         md_parse_metadata(S("Title: A\n"), test_arena, &m).kind);
  assert(ErrKindNone != md_parse_metadata((Bytes){0}, test_arena, &m).kind);
  assert(ErrKindNone !=
         md_parse_metadata(S("Title: A\nTagz: b\n"), test_arena, &m).kind);

  Sb many = sb_make(test_arena, 1024);
  sb_append(&many, S("Title: A\nTags: t"));
  for (usize i = 0; i < TAGS_PER_ARTICLE_MAX; i++) {
    sb_append(&many, S(", t"));
  }
  assert(ErrKindNone !=
         md_parse_metadata(sb_bytes(&many), test_arena, &m).kind);
}

static void test_image_url_and_alt_are_escaped(void) {
  // A real image, with a `&` in its name.
  const u8 png[] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n', 0, 0, 0, 13,
                    'I',  'H', 'D', 'R', 0,    0,    0,    1,    0, 0, 0, 1};
  const Bytes tmp = S("test-a&b.tmp.png");
  test_write_raw(tmp, bytes_make((u8 *)png, sizeof(png)));
  Bytes html = {0};
  // No markup in `alt`, not even the strikethrough markers.
  const Error err = test_render_md(
      S("![a \"quoted\" ~b~ `c` *d*](/blog/test-a&b.tmp.png)\n"), &html);
  test_unlink(tmp);
  assert(ErrKindNone == err.kind);
  assert(test_contains(html, S("alt=\"a &quot;quoted&quot; b c d\"")));
  assert(test_contains(html, S("src=\"/blog/test-a&amp;b.tmp.png\"")));
}

static void test_tag_names_are_escaped(void) {
  Article article =
      test_article(S("a.html"), S("A"), S("2024-01-01T00:00:00+00:00"),
                   S("2024-01-01T00:00:00+00:00"));
  const Bytes tags[] = {S("C & C++")};
  article.tags = tags;
  article.tags_len = 1;

  Bytes html = {0};
  assert(ErrKindNone == tags_page_build(&article, 1, S("<header>"),
                                        S("<footer>"), test_arena, &html)
                            .kind);
  assert(test_contains(html, S("C &amp; C++")));
  assert(!test_contains(html, S(">C & C++<")));
}

static void test_tags_differing_only_in_case_are_rejected(void) {
  Article articles[] = {
      test_article(S("a.html"), S("A"), S("2024-01-01T00:00:00+00:00"),
                   S("2024-01-01T00:00:00+00:00")),
      test_article(S("b.html"), S("B"), S("2024-01-02T00:00:00+00:00"),
                   S("2024-01-02T00:00:00+00:00")),
  };
  const Bytes lower[] = {S("rust")};
  const Bytes upper[] = {S("Rust")};
  articles[0].tags = lower;
  articles[0].tags_len = 1;
  articles[1].tags = upper;
  articles[1].tags_len = 1;

  Bytes html = {0};
  assert(ErrKindNone != tags_page_build(articles, 2, S("<header>"),
                                        S("<footer>"), test_arena, &html)
                            .kind);
}

static void test_tags_page_groups_and_orders(void) {
  Article articles[] = {
      test_article(S("b.html"), S("B"), S("2024-01-02T00:00:00+00:00"),
                   S("2024-01-02T00:00:00+00:00")),
      test_article(S("a.html"), S("A"), S("2024-01-01T00:00:00+00:00"),
                   S("2024-01-01T00:00:00+00:00")),
  };
  const Bytes tags_b[] = {S("Zig"), S("C")};
  const Bytes tags_a[] = {S("C")};
  articles[0].tags = tags_b;
  articles[0].tags_len = 2;
  articles[1].tags = tags_a;
  articles[1].tags_len = 1;

  Bytes html = {0};
  assert(ErrKindNone == tags_page_build(articles, 2, S("<header>"),
                                        S("<footer>"), test_arena, &html)
                            .kind);
  // Tags in order, articles oldest first.
  const Find c =
      bytes_find(html, S("<li id=\"c\"><span class=\"tag\">C</span>: 2"),
                 FindOptionsIndexAtNeedleStart);
  const Find zig =
      bytes_find(html, S("<li id=\"zig\">"), FindOptionsIndexAtNeedleStart);
  const Find a = bytes_find(html, S("a.html"), FindOptionsIndexAtNeedleStart);
  const Find b = bytes_find(html, S("b.html"), FindOptionsIndexAtNeedleStart);
  assert(c.found && zig.found && a.found && b.found);
  assert(c.idx < a.idx && a.idx < b.idx && b.idx < zig.idx);
}

static void test_the_spelling_lint_matches_whole_words(void) {
  assert(ErrKindNone != test_lint_md(S("It uses dtrace here.")).kind);
  assert(ErrKindNone != test_lint_md(S("A 100KB file.")).kind);
  assert(ErrKindNone != test_lint_md(S("Only 4 kb left.")).kind);
  // Punctuation and digits bound a word like whitespace does.
  assert(ErrKindNone != test_lint_md(S("A dtrace-based tool.")).kind);
  assert(ErrKindNone != test_lint_md(S("Reads at 100KB/s.")).kind);
  assert(ErrKindNone != test_lint_md(S("(dtrace)")).kind);
  assert(ErrKindNone != test_lint_md(S("Kb")).kind);
  // Not misspellings.
  assert(ErrKindNone == test_lint_md(S("At the workbench.")).kind);
  assert(ErrKindNone ==
         test_lint_md(S("It uses DTrace, 4 kB and 8 KiB.")).kind);
  assert(ErrKindNone ==
         test_lint_md(S("A 100 kB/s link and an 8 KiB buffer.")).kind);
}

static void test_link_and_code_lint(void) {
  assert(ErrKindNone == test_lint_md(S("[x](https://example.com)")).kind);
  assert(ErrKindNone == test_lint_md(S("[x](/blog/a.html)")).kind);
  assert(ErrKindNone != test_lint_md(S("[x](/a.html)")).kind);
  assert(ErrKindNone != test_lint_md(S("[x](/blog/a.md)")).kind);
  assert(ErrKindNone != test_lint_md(S("[x](/blog/gaultier.github.io)")).kind);

  assert(ErrKindNone == test_lint_md(S("```c\nint x;\n```\n")).kind);
  assert(ErrKindNone != test_lint_md(S("```\nint x;\n```\n")).kind);
  assert(ErrKindNone != test_lint_md(S("```cobol\nx\n```\n")).kind);
}

static void test_code_block_renders_lines(void) {
  // The language is the first word of the info string.
  assert(test_contains(test_render_md_ok(S("```c title\nx\n```\n")),
                       S("<code class=\"language-c\">")));
  const Bytes html = test_render_md_ok(S("```c\na < b\r\n\nc\n\n```\n"));
  assert(test_contains(html, S("<span>C</span>")));
  assert(test_contains(html, S("<code class=\"language-c\">")));
  // The `\r` dropped, and the last blank line too.
  assert(test_contains(
      html, S("<code class=\"language-c\"><span "
              "class=\"code-line\">a &lt; b</span>\n<span "
              "class=\"code-line\"></span>\n<span "
              "class=\"code-line\">c</span></code></pre>\n</div>\n")));
}

static Bytes test_highlight(Bytes lang_name, Bytes code) {
  const HlLang *const lang = hl_lang_find(lang_name);
  assert(lang);
  Sb sb = sb_make(test_arena, 1024);
  HlTokens tokens = {0};
  assert(ErrKindNone == hl_lex(lang, code, test_scratch, &tokens).kind);
  hl_render(&sb, code, tokens);
  return sb_bytes(&sb);
}

#define HL_LINE(s) "<span class=\"code-line\">" s "</span>"
#define HL(kind, s) "<span class=\"hl-" kind "\">" s "</span>"

static void test_code_is_highlighted(void) {
  static const struct {
    Bytes lang;
    Bytes code;
    Bytes html;
  } cases[] = {
      // A token across lines is closed and opened again.
      {S_INIT("c"), S_INIT("/* a\nb */ int x = 1;"),
       S_INIT(HL_LINE(HL("c", "/* a")) "\n" HL_LINE(
           HL("c", "b */") " " HL("t", "int") " x = " HL("s", "1") ";"))},
      {S_INIT("c"), S_INIT("#include <a.h>\nf(\"x\\\"y\"); // z\r\n"),
       S_INIT(HL_LINE(HL("m", "#include &lt;a.h&gt;")) "\n" HL_LINE(
           HL("f", "f") "(" HL("s", "&quot;x\\&quot;y&quot;") "); " HL(
               "c", "// z")))},
      // Unclosed: to the end of the line, or of the block for a backtick.
      {S_INIT("c"), S_INIT("\"ab\nc"),
       S_INIT(HL_LINE(HL("s", "&quot;ab")) "\n" HL_LINE("c"))},
      {S_INIT("go"), S_INIT("`a\nb"),
       S_INIT(HL_LINE(HL("s", "`a")) "\n" HL_LINE(HL("s", "b")))},
      {S_INIT("rust"), S_INIT("r#\"a\"b\"# 'c' &'a Vec<u8> m!(1..2)"),
       S_INIT(HL_LINE(
           HL("s", "r#&quot;a&quot;b&quot;#") " " HL("s", "'c'") " &amp;'a " HL(
               "t",
               "Vec") "&lt;" HL("t",
                                "u8") "&gt; " HL("f",
                                                 "m") "!(" HL("s",
                                                              "1") ".." HL("s",
                                                                           "2") ")"))},
      {S_INIT("rust"), S_INIT("#[derive(Debug)] /* a /* b */ c */ x"),
       S_INIT(HL_LINE(
           HL("m", "#[derive(Debug)]") " " HL("c", "/* a /* b */ c */") " x"))},
      {S_INIT("scheme"), S_INIT("(define (f x) (g #t)) ; c"),
       S_INIT(HL_LINE("(" HL("k", "define") " (" HL("f", "f") " x) (" HL(
           "f", "g") " " HL("s", "#t") ")) " HL("c", "; c")))},
      {S_INIT("sql"), S_INIT("SELECT x FROM t -- c"),
       S_INIT(HL_LINE(
           HL("k", "SELECT") " x " HL("k", "FROM") " t " HL("c", "-- c")))},
      {S_INIT("x86asm"), S_INIT("start:\n  mov rax, 60 ; exit"),
       S_INIT(
           HL_LINE(HL("m", "start:")) "\n" HL_LINE("  " HL("k", "mov") " " HL(
               "t", "rax") ", " HL("s", "60") " " HL("c", "; exit")))},
      {S_INIT("diff"), S_INIT("@@ -1 +1 @@\n-a\n+b\n c"),
       S_INIT(HL_LINE(HL("m", "@@ -1 +1 @@")) "\n" HL_LINE(
           HL("d", "-a")) "\n" HL_LINE(HL("a", "+b")) "\n" HL_LINE(" c"))},
      // A session: commands after a prompt, output as it is.
      {S_INIT("shell"), S_INIT("$ echo \"hi\" a#b # c\nif x"),
       S_INIT(HL_LINE(HL("m", "$") " " HL("t", "echo") " " HL(
           "s", "&quot;hi&quot;") " a#b " HL("c",
                                             "# c")) "\n" HL_LINE("if x"))},
      // A script: all of it is commands.
      {S_INIT("shell"), S_INIT("if x; then\n  y\nfi"),
       S_INIT(HL_LINE(HL("k", "if") " x; " HL("k", "then")) "\n" HL_LINE(
           "  y") "\n" HL_LINE(HL("k", "fi")))},
      // A token over a `\r` before a newline, then a line.
      {S_INIT("c"), S_INIT("// a\r\nb"),
       S_INIT(HL_LINE(HL("c", "// a")) "\n" HL_LINE("b"))},
      {S_INIT("rust"), S_INIT("b\"a\" b'c' '\\n' &'static Foo r#x"),
       S_INIT(HL_LINE(HL("s", "b&quot;a&quot;") " " HL("s", "b'c'") " " HL(
           "s", "'\\n'") " &amp;'" HL("k",
                                      "static") " " HL("t",
                                                       "Foo") " r" HL("m",
                                                                      "#x")))},
      // Unclosed: a raw string to the end of the block, a char not at all.
      {S_INIT("rust"), S_INIT("r\"a\nb"),
       S_INIT(HL_LINE(HL("s", "r&quot;a")) "\n" HL_LINE(HL("s", "b")))},
      {S_INIT("rust"), S_INIT("'\\x"), S_INIT(HL_LINE("'\\x"))},
      {S_INIT("lua"), S_INIT("[[a\nb]] --[[c]] [[d"),
       S_INIT(HL_LINE(HL("s", "[[a")) "\n" HL_LINE(
           HL("s", "b]]") " " HL("c", "--[[c]]") " " HL("s", "[[d")))},
      {S_INIT("odin"), S_INIT("#force_inline f :: proc() {}"),
       S_INIT(
           HL_LINE(HL("m", "#force_inline") " f :: " HL("k", "proc") "() {}"))},
      {S_INIT("plaintext"), S_INIT("int x"), S_INIT(HL_LINE("int x"))},
      // Escaped past the first 8 bytes, which are checked at once.
      {S_INIT("plaintext"), S_INIT("0123456789<&\">x"),
       S_INIT(HL_LINE("0123456789&lt;&amp;&quot;&gt;x"))},
      {S_INIT("c"), S_INIT(""), S_INIT("")},
  };
  for (usize i = 0; i < ARRAY_LEN(cases); i++) {
    const Bytes html = test_highlight(cases[i].lang, cases[i].code);
    if (!bytes_eq(html, cases[i].html)) {
      fprintf(stderr, "case %zu:\n%.*s\n%.*s\n", i, BYTES_FMT(html),
              BYTES_FMT(cases[i].html));
    }
    assert(bytes_eq(html, cases[i].html));
  }
}

// The tokens take the block's size times a token's: more than this arena.
static void test_a_code_block_too_big_for_the_arena_is_an_error(void) {
  u8 mem[64] = {0};
  Arena small = arena_from_mem(mem, sizeof(mem));
  const HlLang *const lang = hl_lang_find(S("c"));
  assert(lang);
  HlTokens tokens = {0};
  assert(ErrKindOOM ==
         hl_lex(lang, S("int x = 1; // A comment."), &small, &tokens).kind);
  assert(0 == tokens.len);
}

// A code block of `len` bytes: its value has no last newline.
__attribute__((warn_unused_result)) static Bytes test_code_block_md(usize len) {
  assert(len > 0);
  Sb sb = sb_make(test_arena, len + 16);
  sb_append(&sb, S("```c\n"));
  for (usize i = 0; i < len; i++) {
    sb_append_byte(&sb, 'x');
  }
  sb_append(&sb, S("\n```\n"));
  return sb_bytes(&sb);
}

static void test_a_code_block_is_limited_in_size(void) {
  const Bytes ok = test_code_block_md(CODE_BLOCK_SIZE_MAX);
  assert(ErrKindNone == test_lint_md(ok).kind);
  Bytes html = {0};
  assert(ErrKindNone == test_render_md(ok, &html).kind);

  // Rendered without a lint first, as `index.md` is.
  const Bytes big = test_code_block_md(CODE_BLOCK_SIZE_MAX + 1);
  assert(ErrKindNone != test_lint_md(big).kind);
  assert(ErrKindNone != test_render_md(big, &html).kind);
}

#undef HL_LINE
#undef HL

static void test_anchors_are_deduplicated_on_the_slug(void) {
  MdDoc doc = {0};
  assert(ErrKindNone ==
         md_parse(S("# Foo!\n\n# Foo?\n\n# Foo!\n"), test_scratch, &doc).kind);
  Titles titles = titles_make(test_scratch);
  assert(ErrKindNone ==
         md_scan(doc.root, S("test.md"), false, &titles, test_scratch).kind);

  assert(3 == titles.len);
  assert(bytes_eq(titles.data[0].slug, S("foo")));
  assert(bytes_eq(titles.data[1].slug, S("foo-1")));
  assert(bytes_eq(titles.data[2].slug, S("foo-2")));
  md_close(&doc);

  // No ASCII letter or digit: a slug all the same.
  assert(ErrKindNone ==
         md_parse(S("# \xf0\x9f\x8e\x89\n\n# \xf0\x9f\x8e\x89\n\n# ?\n"),
                  test_scratch, &doc)
             .kind);
  titles = titles_make(test_scratch);
  assert(ErrKindNone ==
         md_scan(doc.root, S("test.md"), false, &titles, test_scratch).kind);
  assert(3 == titles.len);
  assert(bytes_eq(titles.data[0].slug, S("section")));
  assert(bytes_eq(titles.data[1].slug, S("section-1")));
  assert(bytes_eq(titles.data[2].slug, S("section-2")));
  md_close(&doc);
}

static void test_malformed_git_log_is_an_error_not_a_panic(void) {
  GitStats stats = {0};
  // No empty line after the date.
  assert(ErrKindNone !=
         git_parse_log(S("'2024-01-01T00:00:00+00:00'\nA\ta.md\n"), test_arena,
                       &stats)
             .kind);
  // A modification to a path never added.
  assert(ErrKindNone !=
         git_parse_log(S("'2024-01-01T00:00:00+00:00'\n\nM\tghost.md\n"),
                       test_arena, &stats)
             .kind);
  // An unknown action.
  assert(ErrKindNone !=
         git_parse_log(S("'2024-01-01T00:00:00+00:00'\n\nZ\ta.md\n"),
                       test_arena, &stats)
             .kind);
  static const Bytes invalid[] = {
      S_INIT("''\n\nA\ta.md\n"),
      // Nothing after the date.
      S_INIT("'2024-01-01T00:00:00+00:00'\n"),
      S_INIT("'2024-01-01T00:00:00+00:00'\n\nA\t\n"),
      S_INIT("'2024-01-01T00:00:00+00:00'\n\nD\t\n"),
      S_INIT("'2024-01-01T00:00:00+00:00'\n\nD\tghost.md\n"),
      S_INIT("'2024-01-01T00:00:00+00:00'\n\nR100\t\tb.md\n"),
      // Going back in time.
      S_INIT("'2024-02-01T00:00:00+00:00'\n\nA\ta.md\n"
             "'2024-01-01T00:00:00+00:00'\n\nM\ta.md\n"),
  };
  for (usize i = 0; i < ARRAY_LEN(invalid); i++) {
    assert(ErrKindNone != git_parse_log(invalid[i], test_arena, &stats).kind);
  }
  // An empty log is fine.
  assert(ErrKindNone == git_parse_log((Bytes){0}, test_arena, &stats).kind);
  assert(0 == stats.len);

  // Not a date of `%aI`.
  assert(
      ErrKindNone !=
      git_parse_log(S("'2024-01-01'\n\nA\ta.md\n"), test_arena, &stats).kind);
  // Later in time, earlier as text.
  assert(ErrKindNone ==
         git_parse_log(S("'2025-05-01T10:00:00+02:00'\n\nA\ta.md\n"
                         "'2025-05-01T09:00:00Z'\n\nM\ta.md\n"),
                       test_arena, &stats)
             .kind);
  assert(1 == stats.len);
  assert(bytes_eq(stats.data[0].modification_date, S("2025-05-01T09:00:00Z")));
}

static void test_ignored_markdown_files_match_on_the_file_name(void) {
  assert(is_ignored_markdown_file(S("README.md")));
  assert(is_ignored_markdown_file(S("./todo.md")));
  assert(is_ignored_markdown_file(S("posts/index.md")));
  assert(is_ignored_markdown_file(S("CLAUDE.md")));

  assert(!is_ignored_markdown_file(S("an_article.md")));
  assert(!is_ignored_markdown_file(S("readme.md")));
}

static void test_crash_modified_before_created(void) {
  const GitStat gs = {
      .creation_date = S("2026-01-01T00:00:00+00:00"),
      .modification_date = S("2024-01-01T00:00:00+00:00"),
      .path_from_git_root = S("a.md"),
  };
  git_stat_assert_invariants(&gs);
}

static void test_an_article_modified_before_it_was_created_is_rejected(void) {
  test_expect_crash(test_crash_modified_before_created);
}

static void test_crash_page_not_named_after_its_markdown(void) {
  Article a = test_article(S("a.html"), S("A"), S("2024-01-01T00:00:00+00:00"),
                           S("2024-01-01T00:00:00+00:00"));
  a.html_path = S("other.html");
  article_assert_invariants(&a);
}

static void test_a_page_not_named_after_its_markdown_is_rejected(void) {
  test_expect_crash(test_crash_page_not_named_after_its_markdown);
}

static void test_write_test_file(Bytes path, Bytes content) {
  assert(ErrKindNone == platform_write_file_sync(env_platform_make(), path,
                                                 content, FileSyncClose)
                            .kind);
}

static void test_git_head_read(void) {
  const Bytes dir = test_temp_dir();
  const Bytes cwd = test_cwd();
  test_chdir(dir);
  const Ctx ctx = {
      .platform = env_platform_make(),
      .arena = test_arena,
      .scratch = test_scratch,
  };
  const Bytes a = S("1111111111111111111111111111111111111111");
  const Bytes b = S("2222222222222222222222222222222222222222");
  Bytes head = {0};

  // No `.git` directory, or a worktree's `.git` file: git is asked instead.
  assert(!git_head_read(&ctx, &head));
  test_write_test_file(S(".git"), S("gitdir: /elsewhere\n"));
  assert(!git_head_read(&ctx, &head));
  test_unlink(S(".git"));
  assert(0 == mkdir(".git", 0755));
  assert(0 == mkdir(".git/refs", 0755));
  assert(0 == mkdir(".git/refs/heads", 0755));

  // Detached.
  test_write_test_file(S(".git/HEAD"),
                       S("1111111111111111111111111111111111111111\n"));
  assert(git_head_read(&ctx, &head) && bytes_eq(head, a));

  // A branch, in its own file, or only in `packed-refs`.
  test_write_test_file(S(".git/HEAD"), S("ref: refs/heads/main\n"));
  assert(!git_head_read(&ctx, &head));
  test_write_test_file(
      S(".git/packed-refs"),
      S("# pack-refs with: peeled fully-peeled sorted\n"
        "1111111111111111111111111111111111111111 refs/heads/other\n"
        "2222222222222222222222222222222222222222 refs/heads/main\n"
        "^1111111111111111111111111111111111111111\n"));
  assert(git_head_read(&ctx, &head) && bytes_eq(head, b));
  test_write_test_file(S(".git/refs/heads/main"),
                       S("1111111111111111111111111111111111111111\n"));
  assert(git_head_read(&ctx, &head) && bytes_eq(head, a));

  // Nothing that is not a commit id, or that leaves `.git`.
  test_write_test_file(S(".git/refs/heads/main"), S("garbage\n"));
  assert(!git_head_read(&ctx, &head));
  test_write_test_file(S(".git/HEAD"), S("ref: refs/../../etc/passwd\n"));
  assert(!git_head_read(&ctx, &head));
  test_write_test_file(S(".git/HEAD"), S("something else\n"));
  assert(!git_head_read(&ctx, &head));

  test_chdir(cwd);
}

static void test_git_is_ref_name(void) {
  assert(git_is_ref_name(S("refs/heads/main")));
  assert(git_is_ref_name(S("refs/heads/c-rewrite")));
  assert(!git_is_ref_name(S("refs/")));
  assert(!git_is_ref_name(S("heads/main")));
  assert(!git_is_ref_name(S("refs/../config")));
  assert(!git_is_ref_name(S("refs/heads/a b")));
  assert(!git_is_ref_name(S("refs/heads/a\\b")));
  assert(!git_is_ref_name((Bytes){0}));
}

static void test_render_article_end_to_end(void) {
  // A whole article from a file, as the program renders it.
  const Bytes dir = test_temp_dir();
  const Bytes path = test_path_join(dir, S("a.md"));
  const Bytes md = S("Title: Hello `world`\nTags: C, Go\n---\n\n"
                     "## First\n\nSome *text*[^1].\n\n### Sub\n\n"
                     "| a | b |\n|---|---|\n| 1 | 2 |\n\n"
                     "[^1]: A note.\n");
  Platform *const platform = env_platform_make();
  assert(ErrKindNone ==
         platform_write_file_sync(platform, path, md, FileSyncClose).kind);

  const Ctx ctx = {.platform = platform,
                   .arena = test_arena,
                   .scratch = test_scratch,
                   .html_header = S("<header>"),
                   .html_footer = S("<footer>")};
  const GitStat gs = {.creation_date = S("2024-01-01T00:00:00+00:00"),
                      .modification_date = S("2024-02-01T00:00:00+00:00"),
                      .path_from_git_root = path};
  Article a = {0};
  assert(ErrKindNone == md_render_article(&ctx, gs, &a).kind);
  test_unlink(path);
  assert(0 == rmdir(bytes_to_cstr(dir, test_scratch)));

  assert(bytes_eq(a.text_title, S("Hello world")));
  assert(bytes_eq(a.html_title, S("Hello <code>world</code>")));
  assert(2 == a.tags_len);
  const Bytes html = a.html_output;
  assert(bytes_starts_with(html, AUTOGENERATED_COMMENT));
  assert(bytes_ends_with(html, S("</p>\n<footer>")));
  // The charset first, in the bytes browsers look at.
  assert(
      test_contains(html, S("<head>\n<meta charset=\"utf-8\">\n<title>"
                            "Hello world</title>\n<meta name=\"description\" "
                            "content=\"Hello world\">\n")));
  assert(test_contains(html, S("<link rel=\"canonical\" "
                               "href=\"https://gaultier.github.io/blog/")));
  assert(test_contains(html, S("<meta property=\"article:published_time\" "
                               "content=\"2024-01-01T00:00:00+00:00\">")));
  assert(test_contains(html, S("\"@type\":\"BlogPosting\",\"headline\":"
                               "\"Hello world\"")));
  assert(test_contains(html, S("</script>\n<header>\n<article>\n<div ")));
  assert(test_contains(
      html, S("Published on <time datetime=\"2024-01-01T00:00:00+00:00\">"
              "2024-01-01</time>. Last modified on <time "
              "datetime=\"2024-02-01T00:00:00+00:00\">2024-02-01</time>.")));
  assert(test_contains(html, S("</article>\n<p><a href=\"/blog\">")));
  assert(test_contains(html, S("<a href=\"/blog/articles-by-tag.html#go\" "
                               "class=\"tag\">Go</a> </div>")));
  assert(test_contains(html, S("<details class=\"toc\">")));
  assert(test_contains(html, S("<h2 id=\"first\">")));
  assert(test_contains(html, S("<h3 id=\"sub\">")));
  assert(test_contains(html, S("<th>a</th>")));
  assert(test_contains(html, S("<td>2</td>")));
  assert(test_contains(html, S("<li id=\"fn-1\">")));
}

static void test_an_article_is_described_by_its_first_paragraph(void) {
  const Bytes title = S("T");
  // A note in emphasis, a short paragraph, a heading and a quote are skipped.
  const Bytes md =
      S("*Discussions: [HN](https://example.com), and other places, long "
        "enough.*\n\nShort one.\n\n## A heading long enough to be a summary "
        "if headings counted\n\n> A quote long enough to be a summary, if "
        "quotes at the top counted.\n\n*Some* emphasis and text: a paragraph "
        "that is the summary,\nover two lines with `code` and a "
        "[link](https://example.com).\n\nThe next paragraph, long enough to "
        "be a summary too, but second.\n");
  Sb html = sb_make(test_scratch, 4096);
  Sb summary = sb_make(test_scratch, 512);
  assert(ErrKindNone == md_body_append(md, S("test.md"), false, &html,
                                       test_scratch, NULL, &summary, NULL)
                            .kind);
  assert(bytes_eq(sb_bytes(&summary),
                  S("Some emphasis and text: a paragraph that is the summary, "
                    "over two lines with code and a link.")));
  assert(
      bytes_eq(sb_bytes(&summary),
               article_description(sb_bytes(&summary), title, test_scratch)));

  // Only notes: no summary.
  Sb none = sb_make(test_scratch, 512);
  assert(ErrKindNone ==
         md_body_append(S("*A note long enough to be a summary, but only "
                          "emphasis.*\n\nShort.\n"),
                        S("test.md"), false, &html, test_scratch, NULL, &none,
                        NULL)
             .kind);
  assert(0 == none.len);

  // None: the title.
  assert(bytes_eq(title, article_description(S(""), title, test_scratch)));

  // Long: cut at the last space that leaves room for the `...`.
  Sb words = sb_make(test_arena, 512);
  for (usize i = 0; i < 40; i++) {
    sb_append(&words, S("word "));
  }
  const Bytes cut = article_description(sb_bytes(&words), title, test_scratch);
  assert(bytes_ends_with(cut, S("word...")));
  assert(cut.len <= DESCRIPTION_LEN_MAX);
  assert(cut.len == 31 * 5 - 1 + 3);

  // One long word: cut between two characters, never inside one.
  Sb word = sb_make(test_arena, 512);
  sb_append(&word, S("ab"));
  for (usize i = 0; i < 100; i++) {
    sb_append(&word, S("\xc3\xa9"));
  }
  const Bytes cut_word =
      article_description(sb_bytes(&word), title, test_scratch);
  assert(utf8_is_valid(cut_word));
  assert(bytes_ends_with(cut_word, S("\xc3\xa9...")));
  assert(cut_word.len == 2 + 77 * 2 + 3);
}

static void test_the_head_of_a_page_is_for_search_engines(void) {
  // Not an article: no dates, no structured data.
  Sb sb = sb_make(test_arena, 4096);
  const PageHead home = {.title = S("A \"b\" & c"), .description = S("d")};
  page_head_append(&sb, &home, test_scratch);
  const Bytes html = sb_bytes(&sb);
  assert(test_contains(html, S("<link rel=\"canonical\" "
                               "href=\"https://gaultier.github.io/blog/\">")));
  assert(test_contains(html, S("<meta property=\"og:type\" "
                               "content=\"website\">")));
  assert(test_contains(html, S("<meta property=\"og:title\" content=\"A "
                               "&quot;b&quot; &amp; c\">")));
  assert(!test_contains(html, S("article:")));
  assert(!test_contains(html, S("<script")));

  // A `<` in the structured data cannot close its `<script>`.
  Sb article_sb = sb_make(test_arena, 4096);
  const PageHead article = {.title = S("</script><b>"),
                            .description = S("d"),
                            .path = S("a.html"),
                            .creation_date = S("2024-01-01T00:00:00Z"),
                            .modification_date = S("2024-01-02T00:00:00Z")};
  page_head_append(&article_sb, &article, test_scratch);
  const Bytes article_html = sb_bytes(&article_sb);
  assert(test_contains(article_html,
                       S("\"headline\":\"\\u003c/script>\\u003cb>\"")));
  assert(bytes_ends_with(article_html, S("}}</script>\n")));
  assert(test_contains(
      article_html, S("\"url\":\"https://gaultier.github.io/blog/a.html\"")));
}

static void test_the_sitemap_lists_every_page(void) {
  Article articles[] = {
      test_article(S("old.html"), S("Old"), S("2020-01-01T00:00:00+00:00"),
                   S("2025-01-01T00:00:00+00:00")),
      test_article(S("new.html"), S("New"), S("2024-01-01T00:00:00+00:00"),
                   S("2024-06-01T00:00:00+00:00")),
  };
  const Bytes sitemap =
      sitemap_build(articles, ARRAY_LEN(articles), test_arena);
  // The pages from all articles change with the last of them, which is not
  // the newest. Then the newest article first.
  const Bytes expected =
      S("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<urlset "
        "xmlns=\"http://www.sitemaps.org/schemas/sitemap/0.9\">\n"
        "<url><loc>https://gaultier.github.io/blog/</loc><lastmod>"
        "2025-01-01T00:00:00+00:00</lastmod></url>\n"
        "<url><loc>https://gaultier.github.io/blog/articles-by-tag.html</loc>"
        "<lastmod>2025-01-01T00:00:00+00:00</lastmod></url>\n"
        "<url><loc>https://gaultier.github.io/blog/new.html</loc><lastmod>"
        "2024-06-01T00:00:00+00:00</lastmod></url>\n"
        "<url><loc>https://gaultier.github.io/blog/old.html</loc><lastmod>"
        "2025-01-01T00:00:00+00:00</lastmod></url>\n"
        "</urlset>\n");
  assert(bytes_eq(expected, sitemap));
}

static void test_text_can_be_longer_than_its_markdown(void) {
  // An entity decodes to more bytes than it is spelled with.
  MdTitle title = {0};
  assert(
      ErrKindNone ==
      md_title_render(S("a &nGt; b"), test_arena, test_scratch, &title).kind);
  assert(bytes_eq(title.text, S("a \xe2\x89\xab\xe2\x83\x92 b")));
}

static void test_render_article_errors(void) {
  // A broken article is an error, not a crash.
  const Bytes dir = test_temp_dir();
  const Bytes path = test_path_join(dir, S("a.md"));
  Platform *const platform = env_platform_make();
  const Ctx ctx = {.platform = platform,
                   .arena = test_arena,
                   .scratch = test_scratch,
                   .html_header = S("<header>"),
                   .html_footer = S("<footer>")};
  const GitStat gs = {.creation_date = S("2024-01-01T00:00:00+00:00"),
                      .modification_date = S("2024-02-01T00:00:00+00:00"),
                      .path_from_git_root = path};

  const Bytes cases[] = {
      S("Title: A\nTags: b\n\nno delimiter\n"),
      S("Title: A\nTags: b\n---\n# Top level\n"),
      S("Title: A\nTags: b\n---\ninvalid \xff utf8\n"),
      S("No title\n"),
      // Input that once tripped an assert rather than failing.
      S("Title: \nTags: x\n---\n"),
      S("Title: ```\nTags: x\n---\n"),
      S("Title: A\nTags: x\n---\n```cobol\nx\n```\n"),
      // A heading that is no title: in the title itself, or in a quote.
      S("Title: # A\nTags: x\n---\nBody.\n"),
      S("Title: A\nTags: x\n---\n> ## Quoted\n"),
  };
  for (usize i = 0; i < ARRAY_LEN(cases); i++) {
    assert(
        ErrKindNone ==
        platform_write_file_sync(platform, path, cases[i], FileSyncClose).kind);
    Article a = {0};
    assert(ErrKindNone != md_render_article(&ctx, gs, &a).kind);
  }
  test_unlink(path);

  // Missing file.
  Article a = {0};
  assert(ErrKindNone != md_render_article(&ctx, gs, &a).kind);
  assert(0 == rmdir(bytes_to_cstr(dir, test_scratch)));
}

static void test_every_node_kind_renders(void) {
  const Bytes html =
      test_render_md_ok(S("Some **bold** and\na soft break.\n\n"
                          "<div class=\"note\">Raw block</div>\n\n"
                          "Inline <kbd>Ctrl</kbd> html.\n\n---\n\n"
                          "3. three\n4. four\n"));
  assert(bytes_eq(html, S("<p>Some <strong>bold</strong> and\n"
                          "a soft break.</p>\n"
                          "<div class=\"note\">Raw block</div>\n"
                          "<p>Inline <kbd>Ctrl</kbd> html.</p>\n"
                          "<hr />\n"
                          "<ol start=\"3\">\n<li>three</li>\n<li>four</li>\n"
                          "</ol>\n")));
}

static void test_render_errors(void) {
  // Input the renderer refuses, unlinted as index.md is.
  static const Bytes cases[] = {
      // A heading with no text has no slug.
      S_INIT("##\n"),
      // A footnote is one paragraph.
      S_INIT("x[^a]\n\n[^a]: one\n\n    two\n"),
      S_INIT("```cobol\nx\n```\n"),
  };
  for (usize i = 0; i < ARRAY_LEN(cases); i++) {
    Bytes html = {0};
    assert(ErrKindNone != test_render_md(cases[i], &html).kind);
  }

  // One heading, then one footnote, past the limit.
  Sb md = sb_make(test_arena, 16 * KiB);
  for (usize i = 0; i <= MD_TITLES_MAX; i++) {
    sb_append(&md, S("## h\n\n"));
  }
  Bytes html = {0};
  assert(ErrKindNone != test_render_md(sb_bytes(&md), &html).kind);

  md = sb_make(test_arena, 64 * KiB);
  for (usize i = 0; i <= MD_FOOTNOTES_MAX; i++) {
    sb_append(&md, S("x[^"));
    sb_append_usize(&md, i);
    sb_append(&md, S("]\n\n[^"));
    sb_append_usize(&md, i);
    sb_append(&md, S("]: d\n\n"));
  }
  assert(ErrKindNone != test_render_md(sb_bytes(&md), &html).kind);
}

static void test_codepoint_is_alphabetic_by_block(void) {
  // Letters of every script.
  static const u32 letters[] = {'a',    0xaa,   0xe9,    0x3b1,  0x2c00,
                                0x2e80, 0x4e2d, 0xf900,  0xfe70, 0xff21,
                                0xff41, 0xff66, 0x10000, 0x20000};
  for (usize i = 0; i < ARRAY_LEN(letters); i++) {
    assert(codepoint_is_alphabetic(letters[i]));
  }
  // Punctuation, symbols, marks, emoji and the like.
  static const u32 others[] = {'-',    0xa0,   0xd7,   0x301,  0x2014,
                               0x2e00, 0x3000, 0xe000, 0xfe00, 0xff01,
                               0xff3b, 0xfff0, 0x1f600};
  for (usize i = 0; i < ARRAY_LEN(others); i++) {
    assert(!codepoint_is_alphabetic(others[i]));
  }
}

static void test_each_markdown_file_needs_its_html_file(void) {
  GitStat data[] = {
      {.path_from_git_root = S("a.md")},
      {.path_from_git_root = S("index.md")},
      {.path_from_git_root = S("b.md")},
  };
  const GitStats stats = {.data = data, .len = ARRAY_LEN(data)};
  // `index.md` is the home page's: it has no page of its own.
  assert(ErrKindNone == ensure_each_md_file_has_corresponding_html_file(
                            stats, S("a.html\n\nb.html\nc.html\n"))
                            .kind);
  assert(ErrKindNone != ensure_each_md_file_has_corresponding_html_file(
                            stats, S("a.html\nab.html\n"))
                            .kind);
}

static void test_sh(Bytes cmd) {
  assert(cmd.len > 0);
  assert(0 == system(bytes_to_cstr(cmd, test_scratch)));
}

static void test_write(Platform *platform, Bytes path, Bytes content) {
  assert(ErrKindNone ==
         platform_write_file_sync(platform, path, content, FileSyncClose).kind);
}

__attribute__((warn_unused_result)) static Bytes test_read(Platform *platform,
                                                           Bytes path) {
  Bytes res = {0};
  assert(ErrKindNone == platform_read_file_sync(platform, path, test_arena,
                                                FileSyncClose, &res)
                            .kind);
  return res;
}

// No user configuration: the commits are the same everywhere.
#define TEST_GIT_COMMIT                                                        \
  "git -c user.name=t -c user.email=t@t -c commit.gpgsign=false "              \
  "-c core.hooksPath=/dev/null commit -q -m m"

static void test_generate_all_builds_and_caches(void) {
  // A whole build in a repository of its own: a cold start, a cache hit, a
  // new commit, then a worktree, whose `.git` is a file.
  const Bytes cwd = test_cwd();
  const Bytes base = test_temp_dir();
  test_chdir(base);
  test_sh(S("git init -q repo"));
  test_chdir(test_path_join(base, S("repo")));

  Platform *const platform = env_platform_make();
  test_write(platform, S("header.html"), S("<header>"));
  test_write(platform, S("footer.html"), S("<footer>"));
  test_write(platform, S("index.md"), S("Hello *home*\n"));
  test_write(platform, S("README.md"), S("Not an article.\n"));
  test_write(platform, S("a.md"),
             S("Title: First\nTags: Go\n---\n\n## Intro\n\nA.\n"));
  test_write(platform, S("a.html"), S("x"));
  test_sh(S("git add . && " TEST_GIT_COMMIT));

  Ctx ctx = {
      .platform = platform, .arena = test_arena, .scratch = test_scratch};
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(
      test_contains(test_read(platform, S("a.html")), S("<h2 id=\"intro\">")));
  assert(
      test_contains(test_read(platform, S("index.html")), S("<em>home</em>")));
  assert(test_contains(test_read(platform, S("index.html")), S("First</a>")));
  assert(
      test_contains(test_read(platform, S("articles-by-tag.html")), S("Go")));
  assert(test_contains(test_read(platform, S("feed.xml")), S("First")));
  const Bytes cache = test_read(platform, S(GIT_CACHE_PATH));
  assert(bytes_starts_with(cache, S("blog-git-cache 1\n")));
  assert(test_contains(cache, S("\ta.md\n")));

  // The same HEAD: the cache, unchanged.
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(bytes_eq(cache, test_read(platform, S(GIT_CACHE_PATH))));

  // A new commit: the log since the cache.
  test_write(platform, S("b.md"), S("Title: Second\nTags: C\n---\n\nB.\n"));
  test_write(platform, S("b.html"), S("x"));
  test_sh(S("git add b.md b.html && " TEST_GIT_COMMIT));
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(test_contains(test_read(platform, S(GIT_CACHE_PATH)), S("\tb.md\n")));
  assert(test_contains(test_read(platform, S("feed.xml")), S("Second")));

  // An article committed without its image fails, and the cache stays: the
  // next build checks again.
  test_write(platform, S("c.md"),
             S("Title: Third\nTags: C\n---\n\n![c](c.svg)\n"));
  test_write(platform, S("c.html"), S("x"));
  test_write(platform, S("c.svg"), S("<svg width=\"10\" height=\"20\"></svg>"));
  test_sh(S("git add c.md c.html && " TEST_GIT_COMMIT));
  const Bytes cache_before = test_read(platform, S(GIT_CACHE_PATH));
  assert(ErrKindNone != generate_all(&ctx).kind);
  assert(bytes_eq(cache_before, test_read(platform, S(GIT_CACHE_PATH))));
  test_sh(S("git add c.svg && " TEST_GIT_COMMIT));
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(test_contains(test_read(platform, S(GIT_CACHE_PATH)), S("\tc.md\n")));
  assert(
      test_contains(test_read(platform, S("c.html")),
                    S("src=\"c.svg\" alt=\"c\" width=\"10\" height=\"20\"")));

  // With the generator known, an output whose inputs did not change is not
  // written, unless it is gone. A stale page proves it.
  ctx.generator_hash = 1;
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(test_contains(test_read(platform, S(OUTPUT_CACHE_PATH)),
                       S("\ta.html\n")));
  test_write(platform, S("a.html"), S("stale"));
  test_write(platform, S("index.html"), S("stale"));
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(bytes_eq(test_read(platform, S("a.html")), S("stale")));
  assert(bytes_eq(test_read(platform, S("index.html")), S("stale")));
  test_unlink(S("index.html"));
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(test_contains(test_read(platform, S("index.html")), S("First</a>")));
  // Its markdown changed.
  test_write(platform, S("a.md"),
             S("Title: First\nTags: Go\n---\n\n## Intro\n\nA, again.\n"));
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(test_contains(test_read(platform, S("a.html")), S("A, again.")));
  // Another generator writes everything.
  test_write(platform, S("b.html"), S("stale"));
  ctx.generator_hash = 2;
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(test_contains(test_read(platform, S("b.html")), S("Second")));
  // An image of another size: its page shows the new one.
  test_write(platform, S("c.svg"), S("<svg width=\"30\" height=\"40\"></svg>"));
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(test_contains(test_read(platform, S("c.html")),
                       S("width=\"30\" height=\"40\"")));
  ctx.generator_hash = 0;

  // One broken article: the pages of all articles stay as they were.
  test_write(platform, S("d.md"), S("No metadata.\n"));
  test_write(platform, S("d.html"), S("x"));
  test_write(platform, S("index.html"), S("stale"));
  test_sh(S("git add d.md d.html && " TEST_GIT_COMMIT));
  assert(ErrKindNone != generate_all(&ctx).kind);
  assert(bytes_eq(test_read(platform, S("index.html")), S("stale")));
  test_sh(S("git rm -q d.md d.html && " TEST_GIT_COMMIT));
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(test_contains(test_read(platform, S("index.html")), S("First</a>")));

  // An older commit than the cache's, as after a checkout: the whole log.
  test_sh(S("git stash -q && git checkout -q HEAD~4"));
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(!test_contains(test_read(platform, S(GIT_CACHE_PATH)), S("\tc.md\n")));
  test_sh(S("git checkout -q -f -"));
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(test_contains(test_read(platform, S(GIT_CACHE_PATH)), S("\tc.md\n")));

  test_sh(S("git worktree add -q ../wt"));
  test_chdir(S("../wt"));
  assert(ErrKindNone == generate_all(&ctx).kind);
  assert(test_contains(test_read(platform, S("index.html")), S("Second</a>")));

  test_chdir(cwd);
  Sb cmd = sb_make(test_arena, 64);
  sb_append(&cmd, S("rm -rf "));
  sb_append(&cmd, base);
  test_sh(sb_bytes(&cmd));
}

static void test_image_sizes_are_read_from_headers(void) {
  ImageSize size = {0};
  const u8 png[] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n', 0, 0, 0, 13,
                    'I',  'H', 'D', 'R', 0,    0,    2,    0x80, 0, 0, 1, 0x2c};
  assert(image_size_png(bytes_make((u8 *)png, sizeof(png)), &size));
  assert(640 == size.width && 300 == size.height);
  assert(!image_size_png(bytes_make((u8 *)png, sizeof(png) - 1), &size));

  // Points are 4/3 of a pixel, rounded.
  assert(image_size_svg(S("<?xml?><svg width=\"756pt\" height=\"188pt\" "
                          "viewBox=\"0.00 0.00 755.78 188.00\">"),
                        &size));
  assert(1008 == size.width && 251 == size.height);
  assert(image_size_svg(S("<svg stroke-width=\"2\" width=\"100\" "
                          "height=\"50.5px\">"),
                        &size));
  assert(100 == size.width && 51 == size.height);
  // A relative size: the viewBox.
  assert(image_size_svg(
      S("<svg width=\"100%\" height=\"100%\" viewBox=\"0,0,30.4,20\">"),
      &size));
  assert(30 == size.width && 20 == size.height);
  assert(!image_size_svg(S("<svg width=\"100%\">"), &size));
  assert(!image_size_svg(S("<html>"), &size));

  // WebP: lossy, lossless, then extended.
  u8 webp[30] = {'R', 'I', 'F', 'F',  0,    0,    0,    0,    'W',  'E',
                 'B', 'P', 'V', 'P',  '8',  ' ',  0,    0,    0,    0,
                 0,   0,   0,   0x9d, 0x01, 0x2a, 0x90, 0x01, 0xaa, 0x00};
  assert(image_size_webp(bytes_make(webp, sizeof(webp)), &size));
  assert(400 == size.width && 170 == size.height);
  webp[23] = 0;
  assert(!image_size_webp(bytes_make(webp, sizeof(webp)), &size));
  assert(!image_size_webp(bytes_make(webp, sizeof(webp) - 1), &size));
  // Sides minus one, of 14 bits each: 451 and 490 << 14.
  const u8 lossless[] = {'V', 'P',  '8',  'L',  0,    0,   0,
                         0,   0x2f, 0xc3, 0x81, 0x7a, 0x00};
  memcpy(webp + 12, lossless, sizeof(lossless));
  assert(image_size_webp(bytes_make(webp, sizeof(webp)), &size));
  assert(452 == size.width && 491 == size.height);
  webp[20] = 0;
  assert(!image_size_webp(bytes_make(webp, sizeof(webp)), &size));
  // Sides minus one, of 24 bits each.
  const u8 extended[] = {'V', 'P', '8', 'X',  0,    0,    0,    0,    0,
                         0,   0,   0,   0x63, 0x0d, 0x00, 0x2f, 0x06, 0x00};
  memcpy(webp + 12, extended, sizeof(extended));
  assert(image_size_webp(bytes_make(webp, sizeof(webp)), &size));
  assert(3428 == size.width && 1584 == size.height);
  memcpy(webp + 12, "ALPH", 4);
  assert(!image_size_webp(bytes_make(webp, sizeof(webp)), &size));
  memcpy(webp + 12, "VP8X", 4);
  // Read from a file, by its extension.
  const Bytes webp_path = S("test-image-size.tmp.webp");
  Platform *const platform = env_platform_make();
  assert(ErrKindNone == platform_write_file_sync(platform, webp_path,
                                                 bytes_make(webp, sizeof(webp)),
                                                 FileSyncClose)
                            .kind);
  assert(image_size(webp_path, test_scratch, &size));
  test_unlink(webp_path);
  assert(3428 == size.width && 1584 == size.height);

  // Only the blog's own images are read.
  Bytes path = {0};
  assert(image_local_path(S("/blog/a.png"), &path) &&
         bytes_eq(path, S("a.png")));
  assert(image_local_path(S("a.png"), &path) && bytes_eq(path, S("a.png")));
  assert(!image_local_path(S("https://example.com/a.png"), &path));
  assert(!image_local_path(S("data:image/png;base64,AA"), &path));
  assert(!image_local_path(S("/img/a.png"), &path));
  assert(!image_size(S("nonexistent.png"), test_scratch, &size));

  // Rendered with its size, from a file of the current directory.
  const Bytes tmp = S("test-image-size.tmp.png");
  test_write_raw(tmp, bytes_make((u8 *)png, sizeof(png)));
  Bytes html = {0};
  const Error err = test_render_md(S("![a](test-image-size.tmp.png)\n"), &html);
  test_unlink(tmp);
  assert(ErrKindNone == err.kind);
  assert(test_contains(html, S("alt=\"a\" width=\"640\" height=\"300\" "
                               "loading=\"lazy\"")));

  // A missing one is a broken link, and one from elsewhere is refused.
  static const Bytes invalid[] = {
      S_INIT("![a](/blog/missing.png)\n"), S_INIT("![a](missing.svg)\n"),
      S_INIT("![a](https://example.com/a.png)\n"), S_INIT("![a](/img/a.png)\n"),
      S_INIT("![a](data:image/png;base64,AA)\n")};
  for (usize i = 0; i < ARRAY_LEN(invalid); i++) {
    assert(ErrKindNone != test_render_md(invalid[i], &html).kind);
  }
}

static void test_search_text_and_json(void) {
  Sb json = sb_make(test_scratch, 64);
  sb_append_json_string(&json, S("a\"b\\c\nd\x01"
                                 "\xc3\xa9"));
  assert(bytes_eq(sb_bytes(&json), S("\"a\\\"b\\\\c\\nd\\u0001\xc3\xa9\"")));

  // Code blocks go, blocks end with a line, a soft break stays.
  const Bytes md =
      S("# Title\n\nSome `code` and *more*.\n\n```c\nint x;\n```\n\n"
        "| a | b |\n|---|---|\n| 1 | 2 |\n\nOne\ntwo.\n");
  Sb html = sb_make(test_scratch, 1024);
  Sb text = sb_make(test_scratch, 64);
  const Error err = md_body_append(md, S("test.md"), false, &html, test_scratch,
                                   &text, NULL, NULL);
  assert(ErrKindNone == err.kind);
  assert(bytes_eq(sb_bytes(&text),
                  S("Title\nSome code and more.\na\nb\n1\n2\nOne\ntwo.\n")));
}

// A client of the server of `watch`, on its event loop.
typedef struct {
  Platform *platform;
  i32 fd;
} TestClient;

__attribute__((warn_unused_result)) static TestClient
test_client_connect(Platform *platform, const Server *server, Bytes request) {
  const i32 fd = socket(AF_INET, SOCK_STREAM, 0);
  assert(fd >= 0);
  const struct sockaddr_in addr = {
      .sin_family = AF_INET,
      .sin_port = htons(server->listener.addr.port),
      .sin_addr.s_addr = htonl(SERVER_IP),
  };
  assert(0 == connect(fd, (const struct sockaddr *)&addr, sizeof(addr)));
  if (request.len > 0) {
    assert((isize)request.len == write(fd, request.data, request.len));
  }
  return (TestClient){.platform = platform, .fd = fd};
}

// What the server sends, until `needle` is in it, the server closes, or
// `turns` turns of the loop pass.
__attribute__((warn_unused_result)) static Bytes
test_client_read(TestClient client, Bytes needle, usize turns, bool *closed) {
  Sb sb = sb_make(test_arena, 4096);
  *closed = false;
  for (usize turn = 0; turn < turns; turn++) {
    assert(ErrKindNone ==
           client.platform->run_for_ns(client.platform, Millisecond).kind);
    u8 buf[4096] = {0};
    const isize n = recv(client.fd, buf, sizeof(buf), MSG_DONTWAIT);
    if (0 == n) {
      *closed = true;
      break;
    }
    if (n > 0) {
      sb_append(&sb, bytes_make(buf, (usize)n));
    } else {
      assert(EAGAIN == errno || EWOULDBLOCK == errno);
    }
    if (needle.len > 0 && test_contains(sb_bytes(&sb), needle)) {
      break;
    }
  }
  return sb_bytes(&sb);
}

// The whole response to `request`, which ends with the connection.
__attribute__((warn_unused_result)) static Bytes
test_server_get(Platform *platform, const Server *server, Bytes request) {
  const TestClient client = test_client_connect(platform, server, request);
  bool closed = false;
  const Bytes res = test_client_read(client, (Bytes){0}, 2000, &closed);
  assert(closed);
  assert(0 == close(client.fd));
  return res;
}

static void test_the_server_serves_files_and_reloads(void) {
  Platform *platform = NULL;
  assert(ErrKindNone ==
         platform_init(test_arena, PlatformBackendDefault, &platform).kind);
  Server *const server = arena_alloc(test_arena, 8, sizeof(Server), 1);
  assert(server);
  assert(ErrKindNone == server_start(platform, 0, server).kind);
  assert(server->listener.addr.port > 0);

  // A file, with its length and type.
  Bytes css = {0};
  assert(ErrKindNone == platform_read_file_sync(platform, S("main.css"),
                                                test_arena, FileSyncClose, &css)
                            .kind);
  Bytes res = test_server_get(platform, server,
                              S("GET /blog/main.css?v=1 HTTP/1.1\r\n\r\n"));
  assert(bytes_starts_with(res, S("HTTP/1.1 200\r\n")));
  assert(test_contains(res, S("Content-Type: text/css")));
  assert(bytes_ends_with(res, css));

  res = test_server_get(platform, server, S("GET /blog HTTP/1.1\r\n\r\n"));
  assert(bytes_starts_with(res, S("HTTP/1.1 301\r\n")));
  assert(test_contains(res, S("Location: /blog/index.html")));

  // Missing, outside the root, a directory, too big.
  const Bytes not_found = S("HTTP/1.1 404\r\nConnection: close\r\n\r\n");
  assert(
      bytes_eq(not_found,
               test_server_get(platform, server,
                               S("GET /blog/missing.html HTTP/1.1\r\n\r\n"))));
  assert(bytes_eq(not_found,
                  test_server_get(platform, server,
                                  S("GET /blog/../run.sh HTTP/1.1\r\n\r\n"))));
  assert(bytes_eq(
      not_found,
      test_server_get(platform, server, S("GET /blog/src HTTP/1.1\r\n\r\n"))));
  const Bytes big_path = S("test-server-big.tmp");
  {
    Sb big = sb_make(test_arena, SERVER_FILE_SIZE_MAX + 1);
    for (usize i = 0; i <= SERVER_FILE_SIZE_MAX; i++) {
      sb_append_byte(&big, 'x');
    }
    test_write_test_file(big_path, sb_bytes(&big));
  }
  assert(bytes_eq(
      not_found,
      test_server_get(platform, server,
                      S("GET /blog/test-server-big.tmp HTTP/1.1\r\n\r\n"))));
  assert(0 == unlink(bytes_to_cstr(big_path, test_scratch)));

  // A malformed request is dropped with no answer.
  assert(0 == test_server_get(platform, server, S("NOT HTTP\r\n\r\n")).len);

  // An open page hears of each build, and of the time in between.
  const TestClient page = test_client_connect(
      platform, server, S("GET /blog/live-reload HTTP/1.1\r\n\r\n"));
  bool closed = false;
  res = test_client_read(page, S("\r\n\r\n"), 2000, &closed);
  assert(!closed);
  assert(test_contains(res, S("Content-Type: text/event-stream")));
  server_reload(server);
  res = test_client_read(page, S("data: reload\n\n"), 2000, &closed);
  assert(bytes_eq(res, S("data: reload\n\n")));

  // A client that sends nothing is cut off at the deadline; the page is kept.
  // A few turns first, for it to be accepted.
  const TestClient idle = test_client_connect(platform, server, (Bytes){0});
  res = test_client_read(idle, (Bytes){0}, 20, &closed);
  assert(!closed);
  server_tick(server, UINT64_MAX);
  res = test_client_read(idle, (Bytes){0}, 2000, &closed);
  assert(closed);
  assert(0 == res.len);
  res = test_client_read(page, S(": keepalive\n\n"), 2000, &closed);
  assert(bytes_eq(res, S(": keepalive\n\n")));

  // The page goes: its next write fails and it is closed.
  assert(0 == close(page.fd));
  assert(0 == close(idle.fd));
  server_reload(server);
  for (usize turn = 0; turn < 2000; turn++) {
    assert(ErrKindNone == platform->run_for_ns(platform, Millisecond).kind);
    bool open = false;
    for (usize i = 0; i < SERVER_CONNECTIONS_MAX; i++) {
      open = open || ConnectionStateFree != server->connections[i].state;
    }
    if (!open) {
      break;
    }
    server_reload(server);
  }
  for (usize i = 0; i < SERVER_CONNECTIONS_MAX; i++) {
    assert(ConnectionStateFree == server->connections[i].state);
  }
}

static void test_draft_cache_renders_a_changed_article_only(void) {
  DraftCache cache = {0};
  assert(ErrKindNone == draft_cache_init(env_platform_make(), &cache).kind);
  const Ctx ctx = {.platform = env_platform_make(),
                   .arena = test_arena,
                   .scratch = test_scratch,
                   .draft_cache = &cache};
  const Bytes path = S("test-draft-cache.tmp.md");
  test_write_test_file(path, S("Title: A\nTags: x\n---\n\nOne.\n"));

  // The first build renders it, the next one keeps it.
  ArticleDraft first = {0};
  draft_cache_begin(&cache);
  assert(ErrKindNone == article_draft(&ctx, path, &first).kind);
  assert(!first.cached);
  draft_cache_end(&cache);
  ArticleDraft second = {0};
  draft_cache_begin(&cache);
  assert(ErrKindNone == article_draft(&ctx, path, &second).kind);
  assert(second.cached);
  assert(bytes_eq(first.body_html, second.body_html));
  assert(bytes_eq(first.html_title, second.html_title));
  assert(bytes_eq(first.metadata.tags[0], second.metadata.tags[0]));
  draft_cache_end(&cache);

  // Changed: rendered again.
  test_write_test_file(path, S("Title: A\nTags: x\n---\n\nTwo.\n"));
  ArticleDraft third = {0};
  draft_cache_begin(&cache);
  assert(ErrKindNone == article_draft(&ctx, path, &third).kind);
  assert(!third.cached);
  assert(test_contains(third.body_html, S("Two.")));
  draft_cache_end(&cache);

  // A build without it forgets it.
  draft_cache_begin(&cache);
  draft_cache_end(&cache);
  ArticleDraft fourth = {0};
  draft_cache_begin(&cache);
  assert(ErrKindNone == article_draft(&ctx, path, &fourth).kind);
  assert(!fourth.cached);
  draft_cache_end(&cache);

  // Its image replaced by one of another size: rendered again.
  const Bytes image = S("test-draft-cache.tmp.svg");
  test_write_test_file(image, S("<svg width=\"1\" height=\"2\"></svg>"));
  test_write_test_file(
      path, S("Title: A\nTags: x\n---\n\n![a](test-draft-cache.tmp.svg)\n"));
  ArticleDraft fifth = {0};
  draft_cache_begin(&cache);
  assert(ErrKindNone == article_draft(&ctx, path, &fifth).kind);
  draft_cache_end(&cache);
  test_write_test_file(image, S("<svg width=\"3\" height=\"4\"></svg>"));
  ArticleDraft sixth = {0};
  draft_cache_begin(&cache);
  assert(ErrKindNone == article_draft(&ctx, path, &sixth).kind);
  assert(!sixth.cached);
  assert(test_contains(sixth.body_html, S("width=\"3\" height=\"4\"")));
  draft_cache_end(&cache);
  // The same size again: kept.
  ArticleDraft seventh = {0};
  draft_cache_begin(&cache);
  assert(ErrKindNone == article_draft(&ctx, path, &seventh).kind);
  assert(seventh.cached);
  draft_cache_end(&cache);

  test_unlink(image);
  test_unlink(path);
}

static void test_output_cache_round_trips(void) {
  OutputCacheEntry entries[2] = {
      {.path = S("a.html"), .hash = 0x0123456789abcdefULL},
      {.path = S("search.json"), .hash = 1},
  };
  OutputCacheEntry parsed[OUTPUTS_MAX] = {0};
  OutputCache cache = {.before = parsed, .after = entries, .after_len = 2};
  const Bytes data = output_cache_serialize(&cache, test_arena);
  assert(bytes_eq(data, S("blog-output-cache 1\n"
                          "0123456789abcdef\ta.html\n"
                          "0000000000000001\tsearch.json\n")));
  output_cache_parse(data, &cache);
  assert(2 == cache.before_len);
  assert(bytes_eq(parsed[0].path, S("a.html")));
  assert(0x0123456789abcdefULL == parsed[0].hash);
  assert(1 == parsed[1].hash);

  // Not what this version writes: nothing is skipped.
  const Bytes invalid[] = {
      S(""),
      S("blog-output-cache 2\n0000000000000001\ta.html\n"),
      S("blog-output-cache 1\n000000000000001\ta.html\n"),
      S("blog-output-cache 1\n000000000000000g\ta.html\n"),
      S("blog-output-cache 1\n0000000000000001 a.html\n"),
  };
  for (usize i = 0; i < ARRAY_LEN(invalid); i++) {
    output_cache_parse(invalid[i], &cache);
    assert(0 == cache.before_len);
  }
}

static void test_watch_action_by_name(void) {
  assert(WatchActionGenerate == watch_action(S("an_article.md")));
  assert(WatchActionGenerate == watch_action(S("index.md")));
  assert(WatchActionGenerate == watch_action(S("header.html")));
  assert(WatchActionGenerate == watch_action(S("footer.html")));
  assert(WatchActionReload == watch_action(S("main.css")));
  assert(WatchActionReload == watch_action(S("a.gif")));
  // Their sizes are in the pages.
  assert(WatchActionGenerate == watch_action(S("a.png")));
  assert(WatchActionGenerate == watch_action(S("a.svg")));
  // Ours, or not the blog's: editors' files, and what a build writes.
  assert(WatchActionNone == watch_action(S("README.md")));
  assert(WatchActionNone == watch_action(S("an_article.html")));
  assert(WatchActionNone == watch_action(S("feed.xml")));
  assert(WatchActionNone == watch_action(S("search.json")));
  assert(WatchActionNone == watch_action(S(".blog-git-cache.tmp")));
  assert(WatchActionNone == watch_action(S(".an_article.md.swp")));
  assert(WatchActionNone == watch_action(S("an_article.md~")));
  assert(WatchActionNone == watch_action(S("4913")));
}

static void test(Bytes filter, Arena *arena, Arena *scratch) {
  assert(arena);
  assert(scratch);
  // As in `main`: any test may render code.
  hl_check_langs();

  const struct {
    Bytes name;
    void (*fn)(void);
  } tests[] = {
      {S_INIT("md_arena_realloc"), test_md_arena_realloc},
      {S_INIT("html_slug"), test_html_slug},
      {S_INIT("spelling_sees_characters_around_words"),
       test_spelling_sees_characters_around_words},
      {S_INIT("utf8_walks_are_linear"), test_utf8_walks_are_linear},
      {S_INIT("footnote_identifier_is_ascii_lowercase"),
       test_footnote_identifier_is_ascii_lowercase},
      {S_INIT("feed_titles_are_plain_text_escaped_once"),
       test_feed_titles_are_plain_text_escaped_once},
      {S_INIT("toc_escapes_heading_text"), test_toc_escapes_heading_text},
      {S_INIT("the_document_title_is_escaped_plain_text"),
       test_the_document_title_is_escaped_plain_text},
      {S_INIT("strikethrough_survives_flattening_to_text"),
       test_strikethrough_survives_flattening_to_text},
      {S_INIT("task_list_markers_are_dropped"),
       test_task_list_markers_are_dropped},
      {S_INIT("a_footnote_reference_gets_the_id_of_its_definition"),
       test_a_footnote_reference_gets_the_id_of_its_definition},
      {S_INIT("heading_lint_requires_headings_to_nest_one_level_at_a_time"),
       test_heading_lint_requires_headings_to_nest_one_level_at_a_time},
      {S_INIT("toc_survives_headings_that_do_not_nest"),
       test_toc_survives_headings_that_do_not_nest},
      {S_INIT("an_empty_toc_renders_nothing"),
       test_an_empty_toc_renders_nothing},
      {S_INIT("the_feed_updated_is_the_latest_modification"),
       test_the_feed_updated_is_the_latest_modification},
      {S_INIT("git_stats_are_sorted_by_path"),
       test_git_stats_are_sorted_by_path},
      {S_INIT("git_apply_log_since_any_commit_is_the_full_log"),
       test_git_apply_log_since_any_commit_is_the_full_log},
      {S_INIT("git_is_commit_id"), test_git_is_commit_id},
      {S_INIT("git_cache_round_trips"), test_git_cache_round_trips},
      {S_INIT("git_cache_rejects_what_it_did_not_write"),
       test_git_cache_rejects_what_it_did_not_write},
      {S_INIT("git_log_argv"), test_git_log_argv},
      {S_INIT("git_head_read"), test_git_head_read},
      {S_INIT("git_is_ref_name"), test_git_is_ref_name},
      {S_INIT("a_heading_with_inline_markup_renders"),
       test_a_heading_with_inline_markup_renders},
      {S_INIT("footnotes_keep_their_labels_and_source_order"),
       test_footnotes_keep_their_labels_and_source_order},
      {S_INIT("unsupported_nodes_are_reported_not_panicked_on"),
       test_unsupported_nodes_are_reported_not_panicked_on},
      {S_INIT("the_metadata_delimiter_is_a_line_of_its_own"),
       test_the_metadata_delimiter_is_a_line_of_its_own},
      {S_INIT("metadata_is_parsed_and_trimmed"),
       test_metadata_is_parsed_and_trimmed},
      {S_INIT("image_url_and_alt_are_escaped"),
       test_image_url_and_alt_are_escaped},
      {S_INIT("tag_names_are_escaped"), test_tag_names_are_escaped},
      {S_INIT("tags_differing_only_in_case_are_rejected"),
       test_tags_differing_only_in_case_are_rejected},
      {S_INIT("tags_page_groups_and_orders"), test_tags_page_groups_and_orders},
      {S_INIT("the_spelling_lint_matches_whole_words"),
       test_the_spelling_lint_matches_whole_words},
      {S_INIT("link_and_code_lint"), test_link_and_code_lint},
      {S_INIT("code_block_renders_lines"), test_code_block_renders_lines},
      {S_INIT("code_is_highlighted"), test_code_is_highlighted},
      {S_INIT("a_code_block_is_limited_in_size"),
       test_a_code_block_is_limited_in_size},
      {S_INIT("a_code_block_too_big_for_the_arena_is_an_error"),
       test_a_code_block_too_big_for_the_arena_is_an_error},
      {S_INIT("anchors_are_deduplicated_on_the_slug"),
       test_anchors_are_deduplicated_on_the_slug},
      {S_INIT("malformed_git_log_is_an_error_not_a_panic"),
       test_malformed_git_log_is_an_error_not_a_panic},
      {S_INIT("ignored_markdown_files_match_on_the_file_name"),
       test_ignored_markdown_files_match_on_the_file_name},
      {S_INIT("an_article_modified_before_it_was_created_is_rejected"),
       test_an_article_modified_before_it_was_created_is_rejected},
      {S_INIT("a_page_not_named_after_its_markdown_is_rejected"),
       test_a_page_not_named_after_its_markdown_is_rejected},
      {S_INIT("render_article_end_to_end"), test_render_article_end_to_end},
      {S_INIT("an_article_is_described_by_its_first_paragraph"),
       test_an_article_is_described_by_its_first_paragraph},
      {S_INIT("the_head_of_a_page_is_for_search_engines"),
       test_the_head_of_a_page_is_for_search_engines},
      {S_INIT("the_sitemap_lists_every_page"),
       test_the_sitemap_lists_every_page},
      {S_INIT("text_can_be_longer_than_its_markdown"),
       test_text_can_be_longer_than_its_markdown},
      {S_INIT("render_article_errors"), test_render_article_errors},
      {S_INIT("every_node_kind_renders"), test_every_node_kind_renders},
      {S_INIT("render_errors"), test_render_errors},
      {S_INIT("codepoint_is_alphabetic_by_block"),
       test_codepoint_is_alphabetic_by_block},
      {S_INIT("each_markdown_file_needs_its_html_file"),
       test_each_markdown_file_needs_its_html_file},
      {S_INIT("generate_all_builds_and_caches"),
       test_generate_all_builds_and_caches},
      {S_INIT("image_sizes_are_read_from_headers"),
       test_image_sizes_are_read_from_headers},
      {S_INIT("search_text_and_json"), test_search_text_and_json},
      {S_INIT("the_server_serves_files_and_reloads"),
       test_the_server_serves_files_and_reloads},
      {S_INIT("watch_action_by_name"), test_watch_action_by_name},
      {S_INIT("output_cache_round_trips"), test_output_cache_round_trips},
      {S_INIT("draft_cache_renders_a_changed_article_only"),
       test_draft_cache_renders_a_changed_article_only},
  };

  // Failures are what many tests are after.
  errors_quiet = true;
  test_arena = arena;
  test_scratch = scratch;
  // Test output is not mixed with the program's.
  const i32 saved_stdout = dup(STDOUT_FILENO);
  assert(saved_stdout >= 0);

  usize ran = 0;
  for (usize i = 0; i < ARRAY_LEN(tests); i++) {
    if (filter.len > 0 &&
        !bytes_find(tests[i].name, filter, FindOptionsIndexAtNeedleStart)
             .found) {
      continue;
    }
    fprintf(stderr, "test %.*s ... ", BYTES_FMT(tests[i].name));
    fflush(stderr);

    const Arena arena_saved = *arena;
    const Arena scratch_saved = *scratch;
    // The progress lines of `md_render_article` go nowhere.
    fflush(stdout);
    assert(NULL != freopen("/dev/null", "w", stdout));
    tests[i].fn();
    fflush(stdout);
    assert(dup2(saved_stdout, STDOUT_FILENO) >= 0);
    assert(NULL == md_arena);
    *arena = arena_saved;
    *scratch = scratch_saved;

    fprintf(stderr, "ok\n");
    ran += 1;
  }
  (void)close(saved_stdout);

  fprintf(stderr, "%zu tests passed\n", ran);
  assert(ran > 0 || filter.len > 0);
}

#endif
