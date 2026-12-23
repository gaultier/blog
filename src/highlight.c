// Syntax highlighting of code blocks, done at build time: a small lexer per
// language family, driven by a table of languages. It marks keywords, types,
// strings, comments and the like; it does not parse. `src/main.rs` has the
// same lexer and must give the same tokens.

#pragma once

typedef enum {
  HlKindComment,
  HlKindKeyword,
  // Strings, numbers and literals.
  HlKindString,
  // Types and built-ins.
  HlKindType,
  // A name before `(`.
  HlKindFunction,
  // Preprocessor, attributes, prompts, labels.
  HlKindMeta,
  HlKindAddition,
  HlKindDeletion,
} HlKind;

// A span of the code block. Plain text between tokens has none.
typedef struct {
  usize start;
  usize len;
  HlKind kind;
} HlToken;

typedef struct {
  HlToken *data;
  usize len;
  // The block's length: a token is at least one byte.
  usize cap;
} HlTokens;

typedef enum {
  // No tokens.
  HlFamilyPlain,
  // Driven by the fields of `HlLang`.
  HlFamilyCode,
  // By the first bytes of each line.
  HlFamilyDiff,
  // A block with a `$ ` line is a session: prompts, then commands, and output.
  // Else it is a script.
  HlFamilyShell,
} HlFamily;

typedef enum {
  // The word lists are lowercase.
  HlFlagCaseInsensitive = 1 << 0,
  HlFlagNestedComments = 1 << 1,
  // `#` first on a line, to the end of the line.
  HlFlagHashLineMeta = 1 << 2,
  // `r#"..."#`, and `'a` is a lifetime, not a char.
  HlFlagRustStrings = 1 << 3,
  // `(name` is a call.
  HlFlagCallAfterParen = 1 << 4,
  // `name:` first on a line.
  HlFlagLabelMeta = 1 << 5,
  // `Vec`, `Option`.
  HlFlagUpperIsType = 1 << 6,
} HlFlag;

// Static data, one per language.
typedef struct {
  Bytes name;
  HlFamily family;
  u32 flags;
  // Empty when unused.
  Bytes line_comments[2];
  Bytes block_open;
  Bytes block_close;
  // Spans lines, no escapes.
  Bytes long_string_open;
  Bytes long_string_close;
  // `\` escapes, except in a backtick string, which also spans lines.
  Bytes quotes;
  // Bytes of a name besides ASCII letters, digits, `_` and non-ASCII.
  Bytes ident_extra;
  // `#[attr]`, `#word`. Zero when unused.
  u8 meta_prefix;
  // Sorted, for a binary search.
  const Bytes *keywords;
  usize keywords_len;
  const Bytes *types;
  usize types_len;
  // Shown as strings.
  const Bytes *literals;
  usize literals_len;
} HlLang;

// Longer words are in no list.
#define HL_WORD_MAX 32
// Of nested block comments.
#define HL_COMMENT_DEPTH_MAX 64

static const Bytes HL_AWK_KEYWORDS[] = {
    S_INIT("BEGIN"),  S_INIT("END"),      S_INIT("break"),   S_INIT("continue"),
    S_INIT("delete"), S_INIT("do"),       S_INIT("else"),    S_INIT("exit"),
    S_INIT("for"),    S_INIT("function"), S_INIT("getline"), S_INIT("if"),
    S_INIT("in"),     S_INIT("next"),     S_INIT("print"),   S_INIT("printf"),
    S_INIT("return"), S_INIT("while")};
static const Bytes HL_AWK_TYPES[] = {
    S_INIT("close"),  S_INIT("gsub"),   S_INIT("index"),   S_INIT("length"),
    S_INIT("match"),  S_INIT("split"),  S_INIT("sprintf"), S_INIT("sub"),
    S_INIT("substr"), S_INIT("system"), S_INIT("tolower"), S_INIT("toupper")};
static const Bytes HL_C_KEYWORDS[] = {S_INIT("_Alignas"),
                                      S_INIT("_Alignof"),
                                      S_INIT("_Atomic"),
                                      S_INIT("_Generic"),
                                      S_INIT("_Noreturn"),
                                      S_INIT("_Pragma"),
                                      S_INIT("_Static_assert"),
                                      S_INIT("_Thread_local"),
                                      S_INIT("alignas"),
                                      S_INIT("alignof"),
                                      S_INIT("asm"),
                                      S_INIT("auto"),
                                      S_INIT("break"),
                                      S_INIT("case"),
                                      S_INIT("const"),
                                      S_INIT("continue"),
                                      S_INIT("default"),
                                      S_INIT("do"),
                                      S_INIT("else"),
                                      S_INIT("enum"),
                                      S_INIT("extern"),
                                      S_INIT("for"),
                                      S_INIT("fortran"),
                                      S_INIT("goto"),
                                      S_INIT("if"),
                                      S_INIT("inline"),
                                      S_INIT("noreturn"),
                                      S_INIT("register"),
                                      S_INIT("restrict"),
                                      S_INIT("return"),
                                      S_INIT("sizeof"),
                                      S_INIT("static"),
                                      S_INIT("static_assert"),
                                      S_INIT("struct"),
                                      S_INIT("switch"),
                                      S_INIT("thread_local"),
                                      S_INIT("typedef"),
                                      S_INIT("typeof"),
                                      S_INIT("typeof_unqual"),
                                      S_INIT("union"),
                                      S_INIT("volatile"),
                                      S_INIT("while")};
static const Bytes HL_C_TYPES[] = {S_INIT("FILE"),
                                   S_INIT("_BitInt"),
                                   S_INIT("_Bool"),
                                   S_INIT("_Complex"),
                                   S_INIT("_Decimal128"),
                                   S_INIT("_Decimal128x"),
                                   S_INIT("_Decimal32"),
                                   S_INIT("_Decimal64"),
                                   S_INIT("_Decimal64x"),
                                   S_INIT("_Decimal96"),
                                   S_INIT("_Float128"),
                                   S_INIT("_Float128x"),
                                   S_INIT("_Float16"),
                                   S_INIT("_Float32"),
                                   S_INIT("_Float32x"),
                                   S_INIT("_Float64"),
                                   S_INIT("_Float64x"),
                                   S_INIT("_Imaginary"),
                                   S_INIT("abort"),
                                   S_INIT("abs"),
                                   S_INIT("acos"),
                                   S_INIT("array"),
                                   S_INIT("asin"),
                                   S_INIT("atan"),
                                   S_INIT("atan2"),
                                   S_INIT("auto_ptr"),
                                   S_INIT("bitset"),
                                   S_INIT("bool"),
                                   S_INIT("calloc"),
                                   S_INIT("ceil"),
                                   S_INIT("cerr"),
                                   S_INIT("char"),
                                   S_INIT("cin"),
                                   S_INIT("clog"),
                                   S_INIT("complex"),
                                   S_INIT("constexpr"),
                                   S_INIT("cos"),
                                   S_INIT("cosh"),
                                   S_INIT("cout"),
                                   S_INIT("deque"),
                                   S_INIT("double"),
                                   S_INIT("endl"),
                                   S_INIT("exit"),
                                   S_INIT("exp"),
                                   S_INIT("fabs"),
                                   S_INIT("float"),
                                   S_INIT("floor"),
                                   S_INIT("fmod"),
                                   S_INIT("fprintf"),
                                   S_INIT("fputs"),
                                   S_INIT("free"),
                                   S_INIT("frexp"),
                                   S_INIT("fscanf"),
                                   S_INIT("future"),
                                   S_INIT("imaginary"),
                                   S_INIT("initializer_list"),
                                   S_INIT("int"),
                                   S_INIT("int16_t"),
                                   S_INIT("int32_t"),
                                   S_INIT("int64_t"),
                                   S_INIT("int8_t"),
                                   S_INIT("intptr_t"),
                                   S_INIT("isalnum"),
                                   S_INIT("isalpha"),
                                   S_INIT("iscntrl"),
                                   S_INIT("isdigit"),
                                   S_INIT("isgraph"),
                                   S_INIT("islower"),
                                   S_INIT("isprint"),
                                   S_INIT("ispunct"),
                                   S_INIT("isspace"),
                                   S_INIT("istringstream"),
                                   S_INIT("isupper"),
                                   S_INIT("isxdigit"),
                                   S_INIT("labs"),
                                   S_INIT("ldexp"),
                                   S_INIT("list"),
                                   S_INIT("log"),
                                   S_INIT("log10"),
                                   S_INIT("long"),
                                   S_INIT("make_pair"),
                                   S_INIT("malloc"),
                                   S_INIT("map"),
                                   S_INIT("memchr"),
                                   S_INIT("memcmp"),
                                   S_INIT("memcpy"),
                                   S_INIT("memset"),
                                   S_INIT("modf"),
                                   S_INIT("multimap"),
                                   S_INIT("multiset"),
                                   S_INIT("ostringstream"),
                                   S_INIT("pair"),
                                   S_INIT("pow"),
                                   S_INIT("printf"),
                                   S_INIT("priority_queue"),
                                   S_INIT("ptrdiff_t"),
                                   S_INIT("putchar"),
                                   S_INIT("puts"),
                                   S_INIT("queue"),
                                   S_INIT("realloc"),
                                   S_INIT("scanf"),
                                   S_INIT("set"),
                                   S_INIT("shared_ptr"),
                                   S_INIT("short"),
                                   S_INIT("signed"),
                                   S_INIT("sin"),
                                   S_INIT("sinh"),
                                   S_INIT("size_t"),
                                   S_INIT("snprintf"),
                                   S_INIT("sprintf"),
                                   S_INIT("sqrt"),
                                   S_INIT("sscanf"),
                                   S_INIT("ssize_t"),
                                   S_INIT("stack"),
                                   S_INIT("std"),
                                   S_INIT("stderr"),
                                   S_INIT("stdin"),
                                   S_INIT("stdout"),
                                   S_INIT("strcat"),
                                   S_INIT("strchr"),
                                   S_INIT("strcmp"),
                                   S_INIT("strcpy"),
                                   S_INIT("strcspn"),
                                   S_INIT("string"),
                                   S_INIT("stringstream"),
                                   S_INIT("strlen"),
                                   S_INIT("strncat"),
                                   S_INIT("strncmp"),
                                   S_INIT("strncpy"),
                                   S_INIT("strpbrk"),
                                   S_INIT("strrchr"),
                                   S_INIT("strspn"),
                                   S_INIT("strstr"),
                                   S_INIT("tan"),
                                   S_INIT("tanh"),
                                   S_INIT("terminate"),
                                   S_INIT("tolower"),
                                   S_INIT("toupper"),
                                   S_INIT("uint16_t"),
                                   S_INIT("uint32_t"),
                                   S_INIT("uint64_t"),
                                   S_INIT("uint8_t"),
                                   S_INIT("uintptr_t"),
                                   S_INIT("unique_ptr"),
                                   S_INIT("unordered_map"),
                                   S_INIT("unordered_multimap"),
                                   S_INIT("unordered_multiset"),
                                   S_INIT("unordered_set"),
                                   S_INIT("unsigned"),
                                   S_INIT("vector"),
                                   S_INIT("vfprintf"),
                                   S_INIT("void"),
                                   S_INIT("vprintf"),
                                   S_INIT("vsprintf"),
                                   S_INIT("wstring")};
static const Bytes HL_C_LITERALS[] = {S_INIT("NULL"), S_INIT("false"),
                                      S_INIT("true")};
static const Bytes HL_CMAKE_KEYWORDS[] = {
    S_INIT("add_compile_definitions"),
    S_INIT("add_compile_options"),
    S_INIT("add_custom_command"),
    S_INIT("add_custom_target"),
    S_INIT("add_definitions"),
    S_INIT("add_dependencies"),
    S_INIT("add_executable"),
    S_INIT("add_library"),
    S_INIT("add_link_options"),
    S_INIT("add_subdirectory"),
    S_INIT("add_test"),
    S_INIT("and"),
    S_INIT("aux_source_directory"),
    S_INIT("break"),
    S_INIT("build_command"),
    S_INIT("build_name"),
    S_INIT("cmake_host_system_information"),
    S_INIT("cmake_minimum_required"),
    S_INIT("cmake_parse_arguments"),
    S_INIT("cmake_policy"),
    S_INIT("command"),
    S_INIT("configure_file"),
    S_INIT("continue"),
    S_INIT("create_test_sourcelist"),
    S_INIT("ctest_build"),
    S_INIT("ctest_configure"),
    S_INIT("ctest_coverage"),
    S_INIT("ctest_empty_binary_directory"),
    S_INIT("ctest_memcheck"),
    S_INIT("ctest_read_custom_files"),
    S_INIT("ctest_run_script"),
    S_INIT("ctest_sleep"),
    S_INIT("ctest_start"),
    S_INIT("ctest_submit"),
    S_INIT("ctest_test"),
    S_INIT("ctest_update"),
    S_INIT("ctest_upload"),
    S_INIT("define_property"),
    S_INIT("defined"),
    S_INIT("else"),
    S_INIT("elseif"),
    S_INIT("enable_language"),
    S_INIT("enable_testing"),
    S_INIT("endforeach"),
    S_INIT("endfunction"),
    S_INIT("endif"),
    S_INIT("endmacro"),
    S_INIT("endwhile"),
    S_INIT("equal"),
    S_INIT("exec_program"),
    S_INIT("execute_process"),
    S_INIT("exists"),
    S_INIT("export"),
    S_INIT("export_library_dependencies"),
    S_INIT("false"),
    S_INIT("file"),
    S_INIT("find_file"),
    S_INIT("find_library"),
    S_INIT("find_package"),
    S_INIT("find_path"),
    S_INIT("find_program"),
    S_INIT("fltk_wrap_ui"),
    S_INIT("foreach"),
    S_INIT("function"),
    S_INIT("get_cmake_property"),
    S_INIT("get_directory_property"),
    S_INIT("get_filename_component"),
    S_INIT("get_property"),
    S_INIT("get_source_file_property"),
    S_INIT("get_target_property"),
    S_INIT("get_test_property"),
    S_INIT("greater"),
    S_INIT("greater_equal"),
    S_INIT("if"),
    S_INIT("in_list"),
    S_INIT("include"),
    S_INIT("include_directories"),
    S_INIT("include_external_msproject"),
    S_INIT("include_guard"),
    S_INIT("include_regular_expression"),
    S_INIT("install"),
    S_INIT("install_files"),
    S_INIT("install_programs"),
    S_INIT("install_targets"),
    S_INIT("is_absolute"),
    S_INIT("is_directory"),
    S_INIT("is_newer_than"),
    S_INIT("is_symlink"),
    S_INIT("less"),
    S_INIT("less_equal"),
    S_INIT("link_directories"),
    S_INIT("link_libraries"),
    S_INIT("list"),
    S_INIT("load_cache"),
    S_INIT("load_command"),
    S_INIT("macro"),
    S_INIT("make_directory"),
    S_INIT("mark_as_advanced"),
    S_INIT("matches"),
    S_INIT("math"),
    S_INIT("message"),
    S_INIT("not"),
    S_INIT("off"),
    S_INIT("on"),
    S_INIT("option"),
    S_INIT("or"),
    S_INIT("output_required_files"),
    S_INIT("policy"),
    S_INIT("project"),
    S_INIT("qt5_use_modules"),
    S_INIT("qt5_use_package"),
    S_INIT("qt5_wrap_cpp"),
    S_INIT("qt_wrap_cpp"),
    S_INIT("qt_wrap_ui"),
    S_INIT("remove"),
    S_INIT("remove_definitions"),
    S_INIT("return"),
    S_INIT("separate_arguments"),
    S_INIT("set"),
    S_INIT("set_directory_properties"),
    S_INIT("set_property"),
    S_INIT("set_source_files_properties"),
    S_INIT("set_target_properties"),
    S_INIT("set_tests_properties"),
    S_INIT("site_name"),
    S_INIT("source_group"),
    S_INIT("strequal"),
    S_INIT("strgreater"),
    S_INIT("strgreater_equal"),
    S_INIT("string"),
    S_INIT("strless"),
    S_INIT("strless_equal"),
    S_INIT("subdir_depends"),
    S_INIT("subdirs"),
    S_INIT("target"),
    S_INIT("target_compile_definitions"),
    S_INIT("target_compile_features"),
    S_INIT("target_compile_options"),
    S_INIT("target_include_directories"),
    S_INIT("target_link_directories"),
    S_INIT("target_link_libraries"),
    S_INIT("target_link_options"),
    S_INIT("target_sources"),
    S_INIT("test"),
    S_INIT("true"),
    S_INIT("try_compile"),
    S_INIT("try_run"),
    S_INIT("unset"),
    S_INIT("use_mangled_mesa"),
    S_INIT("utility_source"),
    S_INIT("variable_requires"),
    S_INIT("variable_watch"),
    S_INIT("version_equal"),
    S_INIT("version_greater"),
    S_INIT("version_greater_equal"),
    S_INIT("version_less"),
    S_INIT("version_less_equal"),
    S_INIT("while"),
    S_INIT("write_file")};
static const Bytes HL_CPP_KEYWORDS[] = {S_INIT("_Alignas"),
                                        S_INIT("_Alignof"),
                                        S_INIT("_Atomic"),
                                        S_INIT("_Generic"),
                                        S_INIT("_Noreturn"),
                                        S_INIT("_Static_assert"),
                                        S_INIT("_Thread_local"),
                                        S_INIT("alignas"),
                                        S_INIT("alignof"),
                                        S_INIT("and"),
                                        S_INIT("and_eq"),
                                        S_INIT("asm"),
                                        S_INIT("atomic_cancel"),
                                        S_INIT("atomic_commit"),
                                        S_INIT("atomic_noexcept"),
                                        S_INIT("auto"),
                                        S_INIT("bitand"),
                                        S_INIT("bitor"),
                                        S_INIT("break"),
                                        S_INIT("case"),
                                        S_INIT("catch"),
                                        S_INIT("class"),
                                        S_INIT("co_await"),
                                        S_INIT("co_return"),
                                        S_INIT("co_yield"),
                                        S_INIT("compl"),
                                        S_INIT("concept"),
                                        S_INIT("const"),
                                        S_INIT("const_cast"),
                                        S_INIT("consteval"),
                                        S_INIT("constexpr"),
                                        S_INIT("constinit"),
                                        S_INIT("continue"),
                                        S_INIT("decltype"),
                                        S_INIT("default"),
                                        S_INIT("delete"),
                                        S_INIT("do"),
                                        S_INIT("dynamic_cast"),
                                        S_INIT("else"),
                                        S_INIT("enum"),
                                        S_INIT("explicit"),
                                        S_INIT("export"),
                                        S_INIT("extern"),
                                        S_INIT("false"),
                                        S_INIT("final"),
                                        S_INIT("for"),
                                        S_INIT("friend"),
                                        S_INIT("goto"),
                                        S_INIT("if"),
                                        S_INIT("import"),
                                        S_INIT("inline"),
                                        S_INIT("module"),
                                        S_INIT("mutable"),
                                        S_INIT("namespace"),
                                        S_INIT("new"),
                                        S_INIT("noexcept"),
                                        S_INIT("not"),
                                        S_INIT("not_eq"),
                                        S_INIT("nullptr"),
                                        S_INIT("operator"),
                                        S_INIT("or"),
                                        S_INIT("or_eq"),
                                        S_INIT("override"),
                                        S_INIT("private"),
                                        S_INIT("protected"),
                                        S_INIT("public"),
                                        S_INIT("reflexpr"),
                                        S_INIT("register"),
                                        S_INIT("reinterpret_cast"),
                                        S_INIT("requires"),
                                        S_INIT("restrict"),
                                        S_INIT("return"),
                                        S_INIT("sizeof"),
                                        S_INIT("static"),
                                        S_INIT("static_assert"),
                                        S_INIT("static_cast"),
                                        S_INIT("struct"),
                                        S_INIT("switch"),
                                        S_INIT("synchronized"),
                                        S_INIT("template"),
                                        S_INIT("this"),
                                        S_INIT("thread_local"),
                                        S_INIT("throw"),
                                        S_INIT("transaction_safe"),
                                        S_INIT("transaction_safe_dynamic"),
                                        S_INIT("true"),
                                        S_INIT("try"),
                                        S_INIT("typedef"),
                                        S_INIT("typeid"),
                                        S_INIT("typename"),
                                        S_INIT("union"),
                                        S_INIT("using"),
                                        S_INIT("virtual"),
                                        S_INIT("volatile"),
                                        S_INIT("while"),
                                        S_INIT("xor"),
                                        S_INIT("xor_eq")};
static const Bytes HL_CPP_TYPES[] = {S_INIT("FILE"),
                                     S_INIT("_Bool"),
                                     S_INIT("_Pragma"),
                                     S_INIT("any"),
                                     S_INIT("auto_ptr"),
                                     S_INIT("barrier"),
                                     S_INIT("binary_semaphore"),
                                     S_INIT("bitset"),
                                     S_INIT("bool"),
                                     S_INIT("char"),
                                     S_INIT("char16_t"),
                                     S_INIT("char32_t"),
                                     S_INIT("char8_t"),
                                     S_INIT("complex"),
                                     S_INIT("condition_variable"),
                                     S_INIT("condition_variable_any"),
                                     S_INIT("counting_semaphore"),
                                     S_INIT("deque"),
                                     S_INIT("double"),
                                     S_INIT("false_type"),
                                     S_INIT("flat_map"),
                                     S_INIT("flat_set"),
                                     S_INIT("float"),
                                     S_INIT("future"),
                                     S_INIT("imaginary"),
                                     S_INIT("initializer_list"),
                                     S_INIT("int"),
                                     S_INIT("int16_t"),
                                     S_INIT("int32_t"),
                                     S_INIT("int64_t"),
                                     S_INIT("int8_t"),
                                     S_INIT("intptr_t"),
                                     S_INIT("istringstream"),
                                     S_INIT("jthread"),
                                     S_INIT("latch"),
                                     S_INIT("lock_guard"),
                                     S_INIT("long"),
                                     S_INIT("multimap"),
                                     S_INIT("multiset"),
                                     S_INIT("mutex"),
                                     S_INIT("optional"),
                                     S_INIT("ostringstream"),
                                     S_INIT("packaged_task"),
                                     S_INIT("pair"),
                                     S_INIT("priority_queue"),
                                     S_INIT("promise"),
                                     S_INIT("ptrdiff_t"),
                                     S_INIT("queue"),
                                     S_INIT("recursive_mutex"),
                                     S_INIT("recursive_timed_mutex"),
                                     S_INIT("scoped_lock"),
                                     S_INIT("set"),
                                     S_INIT("shared_future"),
                                     S_INIT("shared_lock"),
                                     S_INIT("shared_mutex"),
                                     S_INIT("shared_ptr"),
                                     S_INIT("shared_timed_mutex"),
                                     S_INIT("short"),
                                     S_INIT("signed"),
                                     S_INIT("size_t"),
                                     S_INIT("ssize_t"),
                                     S_INIT("stack"),
                                     S_INIT("std"),
                                     S_INIT("string"),
                                     S_INIT("string_view"),
                                     S_INIT("stringstream"),
                                     S_INIT("thread"),
                                     S_INIT("timed_mutex"),
                                     S_INIT("true_type"),
                                     S_INIT("tuple"),
                                     S_INIT("uint16_t"),
                                     S_INIT("uint32_t"),
                                     S_INIT("uint64_t"),
                                     S_INIT("uint8_t"),
                                     S_INIT("uintptr_t"),
                                     S_INIT("unique_lock"),
                                     S_INIT("unique_ptr"),
                                     S_INIT("unordered_map"),
                                     S_INIT("unordered_multimap"),
                                     S_INIT("unordered_multiset"),
                                     S_INIT("unordered_set"),
                                     S_INIT("unsigned"),
                                     S_INIT("variant"),
                                     S_INIT("vector"),
                                     S_INIT("void"),
                                     S_INIT("wchar_t"),
                                     S_INIT("weak_ptr"),
                                     S_INIT("wstring"),
                                     S_INIT("wstring_view")};
static const Bytes HL_CPP_LITERALS[] = {S_INIT("NULL"), S_INIT("nullopt")};
static const Bytes HL_CSS_KEYWORDS[] = {S_INIT("import"), S_INIT("important"),
                                        S_INIT("media")};
static const Bytes HL_DOCKERFILE_KEYWORDS[] = {
    S_INIT("add"),         S_INIT("arg"),    S_INIT("as"),
    S_INIT("cmd"),         S_INIT("copy"),   S_INIT("entrypoint"),
    S_INIT("env"),         S_INIT("expose"), S_INIT("from"),
    S_INIT("healthcheck"), S_INIT("label"),  S_INIT("maintainer"),
    S_INIT("onbuild"),     S_INIT("run"),    S_INIT("shell"),
    S_INIT("stopsignal"),  S_INIT("user"),   S_INIT("volume"),
    S_INIT("workdir")};
static const Bytes HL_DTRACE_KEYWORDS[] = {
    S_INIT("BEGIN"), S_INIT("END"),    S_INIT("else"), S_INIT("if"),
    S_INIT("self"),  S_INIT("struct"), S_INIT("this"), S_INIT("typedef")};
static const Bytes HL_DTRACE_TYPES[] = {
    S_INIT("char"),      S_INIT("int"),      S_INIT("int16_t"),
    S_INIT("int32_t"),   S_INIT("int64_t"),  S_INIT("int8_t"),
    S_INIT("intptr_t"),  S_INIT("size_t"),   S_INIT("uint16_t"),
    S_INIT("uint32_t"),  S_INIT("uint64_t"), S_INIT("uint8_t"),
    S_INIT("uintptr_t"), S_INIT("void")};
static const Bytes HL_GNUPLOT_KEYWORDS[] = {
    S_INIT("every"),       S_INIT("for"),   S_INIT("in"),     S_INIT("lines"),
    S_INIT("linespoints"), S_INIT("plot"),  S_INIT("points"), S_INIT("replot"),
    S_INIT("set"),         S_INIT("splot"), S_INIT("title"),  S_INIT("unset"),
    S_INIT("using"),       S_INIT("with")};
static const Bytes HL_GO_KEYWORDS[] = {
    S_INIT("break"),     S_INIT("case"),     S_INIT("chan"),
    S_INIT("const"),     S_INIT("continue"), S_INIT("default"),
    S_INIT("defer"),     S_INIT("else"),     S_INIT("fallthrough"),
    S_INIT("for"),       S_INIT("func"),     S_INIT("go"),
    S_INIT("goto"),      S_INIT("if"),       S_INIT("import"),
    S_INIT("interface"), S_INIT("map"),      S_INIT("package"),
    S_INIT("range"),     S_INIT("return"),   S_INIT("select"),
    S_INIT("struct"),    S_INIT("switch"),   S_INIT("type"),
    S_INIT("var")};
static const Bytes HL_GO_TYPES[] = {
    S_INIT("any"),        S_INIT("append"),  S_INIT("bool"),
    S_INIT("byte"),       S_INIT("cap"),     S_INIT("close"),
    S_INIT("comparable"), S_INIT("complex"), S_INIT("complex128"),
    S_INIT("complex64"),  S_INIT("copy"),    S_INIT("delete"),
    S_INIT("error"),      S_INIT("float32"), S_INIT("float64"),
    S_INIT("imag"),       S_INIT("int"),     S_INIT("int16"),
    S_INIT("int32"),      S_INIT("int64"),   S_INIT("int8"),
    S_INIT("len"),        S_INIT("make"),    S_INIT("new"),
    S_INIT("panic"),      S_INIT("print"),   S_INIT("println"),
    S_INIT("real"),       S_INIT("recover"), S_INIT("rune"),
    S_INIT("string"),     S_INIT("uint"),    S_INIT("uint16"),
    S_INIT("uint32"),     S_INIT("uint64"),  S_INIT("uint8"),
    S_INIT("uintptr")};
static const Bytes HL_GO_LITERALS[] = {S_INIT("false"), S_INIT("iota"),
                                       S_INIT("nil"), S_INIT("true")};
static const Bytes HL_JAVASCRIPT_KEYWORDS[] = {S_INIT("arguments"),
                                               S_INIT("as"),
                                               S_INIT("async"),
                                               S_INIT("await"),
                                               S_INIT("break"),
                                               S_INIT("case"),
                                               S_INIT("catch"),
                                               S_INIT("class"),
                                               S_INIT("console"),
                                               S_INIT("const"),
                                               S_INIT("continue"),
                                               S_INIT("debugger"),
                                               S_INIT("default"),
                                               S_INIT("delete"),
                                               S_INIT("do"),
                                               S_INIT("document"),
                                               S_INIT("else"),
                                               S_INIT("export"),
                                               S_INIT("extends"),
                                               S_INIT("finally"),
                                               S_INIT("for"),
                                               S_INIT("from"),
                                               S_INIT("function"),
                                               S_INIT("global"),
                                               S_INIT("if"),
                                               S_INIT("import"),
                                               S_INIT("in"),
                                               S_INIT("instanceof"),
                                               S_INIT("let"),
                                               S_INIT("localStorage"),
                                               S_INIT("module"),
                                               S_INIT("new"),
                                               S_INIT("of"),
                                               S_INIT("return"),
                                               S_INIT("sessionStorage"),
                                               S_INIT("static"),
                                               S_INIT("super"),
                                               S_INIT("switch"),
                                               S_INIT("this"),
                                               S_INIT("throw"),
                                               S_INIT("try"),
                                               S_INIT("typeof"),
                                               S_INIT("using"),
                                               S_INIT("var"),
                                               S_INIT("void"),
                                               S_INIT("while"),
                                               S_INIT("window"),
                                               S_INIT("with"),
                                               S_INIT("yield")};
static const Bytes HL_JAVASCRIPT_TYPES[] = {S_INIT("Array"),
                                            S_INIT("ArrayBuffer"),
                                            S_INIT("AsyncFunction"),
                                            S_INIT("Atomics"),
                                            S_INIT("BigInt"),
                                            S_INIT("BigInt64Array"),
                                            S_INIT("BigUint64Array"),
                                            S_INIT("Boolean"),
                                            S_INIT("DataView"),
                                            S_INIT("Date"),
                                            S_INIT("Error"),
                                            S_INIT("EvalError"),
                                            S_INIT("Float32Array"),
                                            S_INIT("Float64Array"),
                                            S_INIT("Function"),
                                            S_INIT("Generator"),
                                            S_INIT("GeneratorFunction"),
                                            S_INIT("Int16Array"),
                                            S_INIT("Int32Array"),
                                            S_INIT("Int8Array"),
                                            S_INIT("InternalError"),
                                            S_INIT("Intl"),
                                            S_INIT("JSON"),
                                            S_INIT("Map"),
                                            S_INIT("Math"),
                                            S_INIT("Number"),
                                            S_INIT("Object"),
                                            S_INIT("Promise"),
                                            S_INIT("Proxy"),
                                            S_INIT("RangeError"),
                                            S_INIT("ReferenceError"),
                                            S_INIT("Reflect"),
                                            S_INIT("RegExp"),
                                            S_INIT("Set"),
                                            S_INIT("SharedArrayBuffer"),
                                            S_INIT("String"),
                                            S_INIT("Symbol"),
                                            S_INIT("SyntaxError"),
                                            S_INIT("TypeError"),
                                            S_INIT("URIError"),
                                            S_INIT("Uint16Array"),
                                            S_INIT("Uint32Array"),
                                            S_INIT("Uint8Array"),
                                            S_INIT("Uint8ClampedArray"),
                                            S_INIT("WeakMap"),
                                            S_INIT("WeakSet"),
                                            S_INIT("WebAssembly"),
                                            S_INIT("clearInterval"),
                                            S_INIT("clearTimeout"),
                                            S_INIT("decodeURI"),
                                            S_INIT("decodeURIComponent"),
                                            S_INIT("encodeURI"),
                                            S_INIT("encodeURIComponent"),
                                            S_INIT("escape"),
                                            S_INIT("eval"),
                                            S_INIT("exports"),
                                            S_INIT("isFinite"),
                                            S_INIT("isNaN"),
                                            S_INIT("parseFloat"),
                                            S_INIT("parseInt"),
                                            S_INIT("require"),
                                            S_INIT("setInterval"),
                                            S_INIT("setTimeout"),
                                            S_INIT("unescape")};
static const Bytes HL_JAVASCRIPT_LITERALS[] = {
    S_INIT("Infinity"), S_INIT("NaN"),  S_INIT("false"),
    S_INIT("null"),     S_INIT("true"), S_INIT("undefined")};
static const Bytes HL_JSON_LITERALS[] = {S_INIT("false"), S_INIT("null"),
                                         S_INIT("true")};
static const Bytes HL_KOTLIN_KEYWORDS[] = {
    S_INIT("abstract"),    S_INIT("actual"),      S_INIT("annotation"),
    S_INIT("as"),          S_INIT("break"),       S_INIT("by"),
    S_INIT("catch"),       S_INIT("class"),       S_INIT("companion"),
    S_INIT("const"),       S_INIT("constructor"), S_INIT("continue"),
    S_INIT("crossinline"), S_INIT("data"),        S_INIT("do"),
    S_INIT("dynamic"),     S_INIT("else"),        S_INIT("enum"),
    S_INIT("expect"),      S_INIT("external"),    S_INIT("final"),
    S_INIT("finally"),     S_INIT("for"),         S_INIT("fun"),
    S_INIT("get"),         S_INIT("if"),          S_INIT("import"),
    S_INIT("in"),          S_INIT("infix"),       S_INIT("init"),
    S_INIT("inline"),      S_INIT("inner"),       S_INIT("interface"),
    S_INIT("internal"),    S_INIT("is"),          S_INIT("lateinit"),
    S_INIT("noinline"),    S_INIT("object"),      S_INIT("open"),
    S_INIT("operator"),    S_INIT("out"),         S_INIT("override"),
    S_INIT("package"),     S_INIT("private"),     S_INIT("protected"),
    S_INIT("public"),      S_INIT("reified"),     S_INIT("return"),
    S_INIT("sealed"),      S_INIT("set"),         S_INIT("super"),
    S_INIT("suspend"),     S_INIT("tailrec"),     S_INIT("this"),
    S_INIT("throw"),       S_INIT("try"),         S_INIT("typealias"),
    S_INIT("val"),         S_INIT("var"),         S_INIT("vararg"),
    S_INIT("when"),        S_INIT("where"),       S_INIT("while")};
static const Bytes HL_KOTLIN_TYPES[] = {
    S_INIT("Any"),     S_INIT("Boolean"), S_INIT("Byte"),   S_INIT("Char"),
    S_INIT("Double"),  S_INIT("Float"),   S_INIT("Int"),    S_INIT("Long"),
    S_INIT("Nothing"), S_INIT("Short"),   S_INIT("String"), S_INIT("Unit"),
    S_INIT("Void")};
static const Bytes HL_KOTLIN_LITERALS[] = {S_INIT("false"), S_INIT("null"),
                                           S_INIT("true")};
static const Bytes HL_LUA_KEYWORDS[] = {
    S_INIT("and"),    S_INIT("break"), S_INIT("do"),     S_INIT("else"),
    S_INIT("elseif"), S_INIT("end"),   S_INIT("for"),    S_INIT("function"),
    S_INIT("goto"),   S_INIT("if"),    S_INIT("in"),     S_INIT("local"),
    S_INIT("not"),    S_INIT("or"),    S_INIT("repeat"), S_INIT("return"),
    S_INIT("then"),   S_INIT("until"), S_INIT("while")};
static const Bytes HL_LUA_TYPES[] = {S_INIT("_ENV"),
                                     S_INIT("_G"),
                                     S_INIT("_VERSION"),
                                     S_INIT("__add"),
                                     S_INIT("__call"),
                                     S_INIT("__concat"),
                                     S_INIT("__div"),
                                     S_INIT("__eq"),
                                     S_INIT("__gc"),
                                     S_INIT("__index"),
                                     S_INIT("__le"),
                                     S_INIT("__len"),
                                     S_INIT("__lt"),
                                     S_INIT("__metatable"),
                                     S_INIT("__mod"),
                                     S_INIT("__mode"),
                                     S_INIT("__mul"),
                                     S_INIT("__newindex"),
                                     S_INIT("__pow"),
                                     S_INIT("__sub"),
                                     S_INIT("__tostring"),
                                     S_INIT("__unm"),
                                     S_INIT("abs"),
                                     S_INIT("acos"),
                                     S_INIT("arg"),
                                     S_INIT("asin"),
                                     S_INIT("assert"),
                                     S_INIT("atan"),
                                     S_INIT("atan2"),
                                     S_INIT("byte"),
                                     S_INIT("ceil"),
                                     S_INIT("char"),
                                     S_INIT("clock"),
                                     S_INIT("close"),
                                     S_INIT("collectgarbage"),
                                     S_INIT("concat"),
                                     S_INIT("config"),
                                     S_INIT("coroutine"),
                                     S_INIT("cos"),
                                     S_INIT("cosh"),
                                     S_INIT("cpath"),
                                     S_INIT("create"),
                                     S_INIT("date"),
                                     S_INIT("debug"),
                                     S_INIT("deg"),
                                     S_INIT("difftime"),
                                     S_INIT("dofile"),
                                     S_INIT("dump"),
                                     S_INIT("error"),
                                     S_INIT("execute"),
                                     S_INIT("exit"),
                                     S_INIT("exp"),
                                     S_INIT("find"),
                                     S_INIT("floor"),
                                     S_INIT("flush"),
                                     S_INIT("fmod"),
                                     S_INIT("foreach"),
                                     S_INIT("foreachi"),
                                     S_INIT("format"),
                                     S_INIT("frexp"),
                                     S_INIT("getenv"),
                                     S_INIT("getfenv"),
                                     S_INIT("gethook"),
                                     S_INIT("getinfo"),
                                     S_INIT("getlocal"),
                                     S_INIT("getmetatable"),
                                     S_INIT("getn"),
                                     S_INIT("getregistry"),
                                     S_INIT("getupvalue"),
                                     S_INIT("gfind"),
                                     S_INIT("gmatch"),
                                     S_INIT("gsub"),
                                     S_INIT("huge"),
                                     S_INIT("input"),
                                     S_INIT("insert"),
                                     S_INIT("io"),
                                     S_INIT("ipairs"),
                                     S_INIT("ldexp"),
                                     S_INIT("len"),
                                     S_INIT("lines"),
                                     S_INIT("load"),
                                     S_INIT("loaded"),
                                     S_INIT("loaders"),
                                     S_INIT("loadfile"),
                                     S_INIT("loadlib"),
                                     S_INIT("loadstring"),
                                     S_INIT("log"),
                                     S_INIT("log10"),
                                     S_INIT("lower"),
                                     S_INIT("match"),
                                     S_INIT("math"),
                                     S_INIT("max"),
                                     S_INIT("maxn"),
                                     S_INIT("min"),
                                     S_INIT("mod"),
                                     S_INIT("modf"),
                                     S_INIT("module"),
                                     S_INIT("next"),
                                     S_INIT("open"),
                                     S_INIT("os"),
                                     S_INIT("output"),
                                     S_INIT("package"),
                                     S_INIT("pairs"),
                                     S_INIT("path"),
                                     S_INIT("pcall"),
                                     S_INIT("pi"),
                                     S_INIT("popen"),
                                     S_INIT("pow"),
                                     S_INIT("preload"),
                                     S_INIT("print"),
                                     S_INIT("rad"),
                                     S_INIT("random"),
                                     S_INIT("randomseed"),
                                     S_INIT("rawequal"),
                                     S_INIT("rawget"),
                                     S_INIT("rawset"),
                                     S_INIT("read"),
                                     S_INIT("remove"),
                                     S_INIT("rename"),
                                     S_INIT("rep"),
                                     S_INIT("require"),
                                     S_INIT("resume"),
                                     S_INIT("reverse"),
                                     S_INIT("running"),
                                     S_INIT("seeall"),
                                     S_INIT("select"),
                                     S_INIT("self"),
                                     S_INIT("setfenv"),
                                     S_INIT("sethook"),
                                     S_INIT("setlocal"),
                                     S_INIT("setlocale"),
                                     S_INIT("setmetatable"),
                                     S_INIT("setn"),
                                     S_INIT("setupvalue"),
                                     S_INIT("sin"),
                                     S_INIT("sinh"),
                                     S_INIT("sort"),
                                     S_INIT("sqrt"),
                                     S_INIT("status"),
                                     S_INIT("stderr"),
                                     S_INIT("stdin"),
                                     S_INIT("stdout"),
                                     S_INIT("string"),
                                     S_INIT("sub"),
                                     S_INIT("table"),
                                     S_INIT("tan"),
                                     S_INIT("tanh"),
                                     S_INIT("time"),
                                     S_INIT("tmpfile"),
                                     S_INIT("tmpname"),
                                     S_INIT("tonumber"),
                                     S_INIT("tostring"),
                                     S_INIT("traceback"),
                                     S_INIT("type"),
                                     S_INIT("unpack"),
                                     S_INIT("upper"),
                                     S_INIT("wrap"),
                                     S_INIT("write"),
                                     S_INIT("xpcall"),
                                     S_INIT("yield")};
static const Bytes HL_LUA_LITERALS[] = {S_INIT("false"), S_INIT("nil"),
                                        S_INIT("true")};
static const Bytes HL_MAKEFILE_KEYWORDS[] = {
    S_INIT("-include"), S_INIT("define"),   S_INIT("else"),
    S_INIT("endef"),    S_INIT("endif"),    S_INIT("export"),
    S_INIT("ifdef"),    S_INIT("ifeq"),     S_INIT("ifndef"),
    S_INIT("ifneq"),    S_INIT("include"),  S_INIT("override"),
    S_INIT("private"),  S_INIT("sinclude"), S_INIT("undefine"),
    S_INIT("unexport"), S_INIT("vpath")};
static const Bytes HL_ODIN_KEYWORDS[] = {
    S_INIT("auto_cast"), S_INIT("bit_field"), S_INIT("bit_set"),
    S_INIT("break"),     S_INIT("case"),      S_INIT("cast"),
    S_INIT("context"),   S_INIT("continue"),  S_INIT("defer"),
    S_INIT("distinct"),  S_INIT("do"),        S_INIT("dynamic"),
    S_INIT("else"),      S_INIT("enum"),      S_INIT("fallthrough"),
    S_INIT("for"),       S_INIT("foreign"),   S_INIT("if"),
    S_INIT("import"),    S_INIT("in"),        S_INIT("map"),
    S_INIT("matrix"),    S_INIT("not_in"),    S_INIT("or_else"),
    S_INIT("or_return"), S_INIT("package"),   S_INIT("proc"),
    S_INIT("return"),    S_INIT("struct"),    S_INIT("switch"),
    S_INIT("transmute"), S_INIT("type_of"),   S_INIT("typeid"),
    S_INIT("union"),     S_INIT("using"),     S_INIT("when"),
    S_INIT("where")};
static const Bytes HL_ODIN_TYPES[] = {
    S_INIT("abs"),       S_INIT("align_of"),     S_INIT("any"),
    S_INIT("b16"),       S_INIT("b32"),          S_INIT("b64"),
    S_INIT("b8"),        S_INIT("bool"),         S_INIT("byte"),
    S_INIT("cap"),       S_INIT("clamp"),        S_INIT("complex"),
    S_INIT("conj"),      S_INIT("cstring"),      S_INIT("expand_to_tuple"),
    S_INIT("f16"),       S_INIT("f32"),          S_INIT("f64"),
    S_INIT("i128"),      S_INIT("i16"),          S_INIT("i32"),
    S_INIT("i64"),       S_INIT("i8"),           S_INIT("imag"),
    S_INIT("int"),       S_INIT("jmag"),         S_INIT("kmag"),
    S_INIT("len"),       S_INIT("max"),          S_INIT("min"),
    S_INIT("offset_of"), S_INIT("quaternion"),   S_INIT("rawptr"),
    S_INIT("real"),      S_INIT("rune"),         S_INIT("size_of"),
    S_INIT("soa_unzip"), S_INIT("soa_zip"),      S_INIT("string"),
    S_INIT("swizzle"),   S_INIT("type_info_of"), S_INIT("typeid_of"),
    S_INIT("u128"),      S_INIT("u16"),          S_INIT("u32"),
    S_INIT("u64"),       S_INIT("u8"),           S_INIT("uint"),
    S_INIT("uintptr")};
static const Bytes HL_ODIN_LITERALS[] = {S_INIT("false"), S_INIT("nil"),
                                         S_INIT("true")};
static const Bytes HL_RUST_KEYWORDS[] = {
    S_INIT("Self"),    S_INIT("abstract"), S_INIT("as"),       S_INIT("async"),
    S_INIT("await"),   S_INIT("become"),   S_INIT("box"),      S_INIT("break"),
    S_INIT("const"),   S_INIT("continue"), S_INIT("crate"),    S_INIT("do"),
    S_INIT("dyn"),     S_INIT("else"),     S_INIT("enum"),     S_INIT("extern"),
    S_INIT("false"),   S_INIT("final"),    S_INIT("fn"),       S_INIT("for"),
    S_INIT("if"),      S_INIT("impl"),     S_INIT("in"),       S_INIT("let"),
    S_INIT("loop"),    S_INIT("macro"),    S_INIT("match"),    S_INIT("mod"),
    S_INIT("move"),    S_INIT("mut"),      S_INIT("override"), S_INIT("priv"),
    S_INIT("pub"),     S_INIT("ref"),      S_INIT("return"),   S_INIT("self"),
    S_INIT("static"),  S_INIT("struct"),   S_INIT("super"),    S_INIT("trait"),
    S_INIT("true"),    S_INIT("try"),      S_INIT("type"),     S_INIT("typeof"),
    S_INIT("union"),   S_INIT("unsafe"),   S_INIT("unsized"),  S_INIT("use"),
    S_INIT("virtual"), S_INIT("where"),    S_INIT("while"),    S_INIT("yield")};
static const Bytes HL_RUST_TYPES[] = {S_INIT("AsMut"),
                                      S_INIT("AsRef"),
                                      S_INIT("Box"),
                                      S_INIT("Clone"),
                                      S_INIT("Copy"),
                                      S_INIT("Debug"),
                                      S_INIT("Default"),
                                      S_INIT("DoubleEndedIterator"),
                                      S_INIT("Drop"),
                                      S_INIT("Eq"),
                                      S_INIT("ExactSizeIterator"),
                                      S_INIT("Extend"),
                                      S_INIT("Fn"),
                                      S_INIT("FnMut"),
                                      S_INIT("FnOnce"),
                                      S_INIT("From"),
                                      S_INIT("Into"),
                                      S_INIT("IntoIterator"),
                                      S_INIT("Iterator"),
                                      S_INIT("Option"),
                                      S_INIT("Ord"),
                                      S_INIT("PartialEq"),
                                      S_INIT("PartialOrd"),
                                      S_INIT("Result"),
                                      S_INIT("Send"),
                                      S_INIT("Sized"),
                                      S_INIT("SliceConcatExt"),
                                      S_INIT("String"),
                                      S_INIT("Sync"),
                                      S_INIT("ToOwned"),
                                      S_INIT("ToString"),
                                      S_INIT("Vec"),
                                      S_INIT("bool"),
                                      S_INIT("char"),
                                      S_INIT("f32"),
                                      S_INIT("f64"),
                                      S_INIT("i128"),
                                      S_INIT("i16"),
                                      S_INIT("i32"),
                                      S_INIT("i64"),
                                      S_INIT("i8"),
                                      S_INIT("isize"),
                                      S_INIT("str"),
                                      S_INIT("u128"),
                                      S_INIT("u16"),
                                      S_INIT("u32"),
                                      S_INIT("u64"),
                                      S_INIT("u8"),
                                      S_INIT("usize")};
static const Bytes HL_RUST_LITERALS[] = {S_INIT("Err"), S_INIT("None"),
                                         S_INIT("Ok"), S_INIT("Some")};
static const Bytes HL_SCHEME_KEYWORDS[] = {
    S_INIT("and"),           S_INIT("begin"),   S_INIT("case"),
    S_INIT("cond"),          S_INIT("define"),  S_INIT("define-record-type"),
    S_INIT("define-syntax"), S_INIT("delay"),   S_INIT("do"),
    S_INIT("else"),          S_INIT("if"),      S_INIT("lambda"),
    S_INIT("let"),           S_INIT("let*"),    S_INIT("let-values"),
    S_INIT("letrec"),        S_INIT("letrec*"), S_INIT("or"),
    S_INIT("quasiquote"),    S_INIT("quote"),   S_INIT("set!"),
    S_INIT("syntax-rules"),  S_INIT("unless"),  S_INIT("when")};
static const Bytes HL_SCHEME_TYPES[] = {
    S_INIT("*"),
    S_INIT("+"),
    S_INIT("-"),
    S_INIT("..."),
    S_INIT("/"),
    S_INIT("<"),
    S_INIT("<="),
    S_INIT("="),
    S_INIT("=>"),
    S_INIT(">"),
    S_INIT(">="),
    S_INIT("abs"),
    S_INIT("acos"),
    S_INIT("angle"),
    S_INIT("append"),
    S_INIT("apply"),
    S_INIT("asin"),
    S_INIT("assoc"),
    S_INIT("assq"),
    S_INIT("assv"),
    S_INIT("atan"),
    S_INIT("boolean?"),
    S_INIT("caar"),
    S_INIT("cadr"),
    S_INIT("call-with-current-continuation"),
    S_INIT("call-with-input-file"),
    S_INIT("call-with-output-file"),
    S_INIT("call-with-values"),
    S_INIT("call/cc"),
    S_INIT("car"),
    S_INIT("case-lambda"),
    S_INIT("cdddar"),
    S_INIT("cddddr"),
    S_INIT("cdr"),
    S_INIT("ceiling"),
    S_INIT("char->integer"),
    S_INIT("char-alphabetic?"),
    S_INIT("char-ci<=?"),
    S_INIT("char-ci<?"),
    S_INIT("char-ci=?"),
    S_INIT("char-ci>=?"),
    S_INIT("char-ci>?"),
    S_INIT("char-downcase"),
    S_INIT("char-lower-case?"),
    S_INIT("char-numeric?"),
    S_INIT("char-ready?"),
    S_INIT("char-upcase"),
    S_INIT("char-upper-case?"),
    S_INIT("char-whitespace?"),
    S_INIT("char<=?"),
    S_INIT("char<?"),
    S_INIT("char=?"),
    S_INIT("char>=?"),
    S_INIT("char>?"),
    S_INIT("char?"),
    S_INIT("class"),
    S_INIT("close-input-port"),
    S_INIT("close-output-port"),
    S_INIT("complex?"),
    S_INIT("cons"),
    S_INIT("cos"),
    S_INIT("current-input-port"),
    S_INIT("current-output-port"),
    S_INIT("define-class"),
    S_INIT("denominator"),
    S_INIT("display"),
    S_INIT("dynamic-wind"),
    S_INIT("eof-object?"),
    S_INIT("eq?"),
    S_INIT("equal?"),
    S_INIT("eqv?"),
    S_INIT("eval"),
    S_INIT("even?"),
    S_INIT("exact->inexact"),
    S_INIT("exact?"),
    S_INIT("exit-handler"),
    S_INIT("exp"),
    S_INIT("expt"),
    S_INIT("field"),
    S_INIT("floor"),
    S_INIT("for-each"),
    S_INIT("force"),
    S_INIT("gcd"),
    S_INIT("imag-part"),
    S_INIT("import"),
    S_INIT("inexact->exact"),
    S_INIT("inexact?"),
    S_INIT("inherit"),
    S_INIT("init-field"),
    S_INIT("input-port?"),
    S_INIT("integer->char"),
    S_INIT("integer?"),
    S_INIT("interaction-environment"),
    S_INIT("interface"),
    S_INIT("lcm"),
    S_INIT("length"),
    S_INIT("let*-values"),
    S_INIT("let-syntax"),
    S_INIT("let/ec"),
    S_INIT("letrec-syntax"),
    S_INIT("list"),
    S_INIT("list->string"),
    S_INIT("list->vector"),
    S_INIT("list-ref"),
    S_INIT("list-tail"),
    S_INIT("list?"),
    S_INIT("load"),
    S_INIT("log"),
    S_INIT("magnitude"),
    S_INIT("make-polar"),
    S_INIT("make-rectangular"),
    S_INIT("make-string"),
    S_INIT("make-vector"),
    S_INIT("map"),
    S_INIT("max"),
    S_INIT("member"),
    S_INIT("memq"),
    S_INIT("memv"),
    S_INIT("min"),
    S_INIT("mixin"),
    S_INIT("modulo"),
    S_INIT("negative?"),
    S_INIT("newline"),
    S_INIT("not"),
    S_INIT("null-environment"),
    S_INIT("null?"),
    S_INIT("number->string"),
    S_INIT("number?"),
    S_INIT("numerator"),
    S_INIT("odd?"),
    S_INIT("open-input-file"),
    S_INIT("open-output-file"),
    S_INIT("opt-lambda"),
    S_INIT("output-port?"),
    S_INIT("override"),
    S_INIT("pair?"),
    S_INIT("peek-char"),
    S_INIT("port?"),
    S_INIT("positive?"),
    S_INIT("procedure?"),
    S_INIT("protect"),
    S_INIT("provide"),
    S_INIT("public"),
    S_INIT("quotient"),
    S_INIT("rational?"),
    S_INIT("rationalize"),
    S_INIT("read"),
    S_INIT("read-char"),
    S_INIT("real-part"),
    S_INIT("real?"),
    S_INIT("remainder"),
    S_INIT("rename"),
    S_INIT("require"),
    S_INIT("require-for-syntax"),
    S_INIT("reverse"),
    S_INIT("round"),
    S_INIT("scheme-report-environment"),
    S_INIT("set-car!"),
    S_INIT("set-cdr!"),
    S_INIT("sin"),
    S_INIT("sqrt"),
    S_INIT("string"),
    S_INIT("string->list"),
    S_INIT("string->number"),
    S_INIT("string->symbol"),
    S_INIT("string-append"),
    S_INIT("string-ci<=?"),
    S_INIT("string-ci<?"),
    S_INIT("string-ci=?"),
    S_INIT("string-ci>=?"),
    S_INIT("string-ci>?"),
    S_INIT("string-copy"),
    S_INIT("string-fill!"),
    S_INIT("string-length"),
    S_INIT("string-ref"),
    S_INIT("string-set!"),
    S_INIT("string<=?"),
    S_INIT("string<?"),
    S_INIT("string=?"),
    S_INIT("string>=?"),
    S_INIT("string>?"),
    S_INIT("string?"),
    S_INIT("substring"),
    S_INIT("symbol->string"),
    S_INIT("symbol?"),
    S_INIT("syntax"),
    S_INIT("syntax-case"),
    S_INIT("syntax-error"),
    S_INIT("tan"),
    S_INIT("transcript-off"),
    S_INIT("transcript-on"),
    S_INIT("truncate"),
    S_INIT("unit/sig"),
    S_INIT("values"),
    S_INIT("vector"),
    S_INIT("vector->list"),
    S_INIT("vector-fill!"),
    S_INIT("vector-length"),
    S_INIT("vector-ref"),
    S_INIT("vector-set!"),
    S_INIT("with-input-from-file"),
    S_INIT("with-output-to-file"),
    S_INIT("with-syntax"),
    S_INIT("write"),
    S_INIT("write-char"),
    S_INIT("zero?")};
static const Bytes HL_SCHEME_LITERALS[] = {S_INIT("#f"), S_INIT("#t")};
static const Bytes HL_SQL_KEYWORDS[] = {
    S_INIT("add"),
    S_INIT("all"),
    S_INIT("allocate"),
    S_INIT("alter"),
    S_INIT("and"),
    S_INIT("any"),
    S_INIT("are"),
    S_INIT("array"),
    S_INIT("array_max_cardinality"),
    S_INIT("as"),
    S_INIT("asc"),
    S_INIT("asensitive"),
    S_INIT("asymmetric"),
    S_INIT("at"),
    S_INIT("atomic"),
    S_INIT("authorization"),
    S_INIT("begin"),
    S_INIT("begin_frame"),
    S_INIT("begin_partition"),
    S_INIT("between"),
    S_INIT("bigint"),
    S_INIT("binary"),
    S_INIT("blob"),
    S_INIT("boolean"),
    S_INIT("both"),
    S_INIT("by"),
    S_INIT("call"),
    S_INIT("called"),
    S_INIT("cardinality"),
    S_INIT("cascaded"),
    S_INIT("case"),
    S_INIT("char"),
    S_INIT("char_length"),
    S_INIT("character"),
    S_INIT("character_length"),
    S_INIT("check"),
    S_INIT("classifier"),
    S_INIT("clob"),
    S_INIT("close"),
    S_INIT("collate"),
    S_INIT("collation"),
    S_INIT("collect"),
    S_INIT("column"),
    S_INIT("commit"),
    S_INIT("condition"),
    S_INIT("connect"),
    S_INIT("constraint"),
    S_INIT("contains"),
    S_INIT("convert"),
    S_INIT("copy"),
    S_INIT("corresponding"),
    S_INIT("create"),
    S_INIT("cross"),
    S_INIT("cube"),
    S_INIT("current"),
    S_INIT("current_catalog"),
    S_INIT("current_date"),
    S_INIT("current_default_transform_group"),
    S_INIT("current_path"),
    S_INIT("current_role"),
    S_INIT("current_row"),
    S_INIT("current_schema"),
    S_INIT("current_time"),
    S_INIT("current_timestamp"),
    S_INIT("current_transform_group_for_type"),
    S_INIT("current_user"),
    S_INIT("cursor"),
    S_INIT("cycle"),
    S_INIT("date"),
    S_INIT("day"),
    S_INIT("deallocate"),
    S_INIT("dec"),
    S_INIT("decfloat"),
    S_INIT("decimal"),
    S_INIT("declare"),
    S_INIT("default"),
    S_INIT("define"),
    S_INIT("delete"),
    S_INIT("desc"),
    S_INIT("describe"),
    S_INIT("deterministic"),
    S_INIT("disconnect"),
    S_INIT("distinct"),
    S_INIT("double"),
    S_INIT("drop"),
    S_INIT("dynamic"),
    S_INIT("each"),
    S_INIT("else"),
    S_INIT("empty"),
    S_INIT("end"),
    S_INIT("end_frame"),
    S_INIT("end_partition"),
    S_INIT("equals"),
    S_INIT("escape"),
    S_INIT("every"),
    S_INIT("except"),
    S_INIT("exec"),
    S_INIT("execute"),
    S_INIT("exists"),
    S_INIT("explain"),
    S_INIT("external"),
    S_INIT("false"),
    S_INIT("fetch"),
    S_INIT("filter"),
    S_INIT("final"),
    S_INIT("first"),
    S_INIT("float"),
    S_INIT("for"),
    S_INIT("foreign"),
    S_INIT("frame_row"),
    S_INIT("free"),
    S_INIT("from"),
    S_INIT("full"),
    S_INIT("function"),
    S_INIT("fusion"),
    S_INIT("get"),
    S_INIT("global"),
    S_INIT("grant"),
    S_INIT("group"),
    S_INIT("grouping"),
    S_INIT("groups"),
    S_INIT("having"),
    S_INIT("hold"),
    S_INIT("hour"),
    S_INIT("identity"),
    S_INIT("if"),
    S_INIT("in"),
    S_INIT("index"),
    S_INIT("indicator"),
    S_INIT("initial"),
    S_INIT("inner"),
    S_INIT("inout"),
    S_INIT("insensitive"),
    S_INIT("insert"),
    S_INIT("int"),
    S_INIT("integer"),
    S_INIT("intersect"),
    S_INIT("intersection"),
    S_INIT("interval"),
    S_INIT("into"),
    S_INIT("is"),
    S_INIT("join"),
    S_INIT("key"),
    S_INIT("language"),
    S_INIT("large"),
    S_INIT("last"),
    S_INIT("lateral"),
    S_INIT("leading"),
    S_INIT("left"),
    S_INIT("like"),
    S_INIT("like_regex"),
    S_INIT("limit"),
    S_INIT("local"),
    S_INIT("localtime"),
    S_INIT("localtimestamp"),
    S_INIT("match"),
    S_INIT("match_number"),
    S_INIT("match_recognize"),
    S_INIT("matches"),
    S_INIT("member"),
    S_INIT("merge"),
    S_INIT("method"),
    S_INIT("minute"),
    S_INIT("modifies"),
    S_INIT("module"),
    S_INIT("month"),
    S_INIT("multiset"),
    S_INIT("national"),
    S_INIT("natural"),
    S_INIT("nchar"),
    S_INIT("nclob"),
    S_INIT("new"),
    S_INIT("no"),
    S_INIT("none"),
    S_INIT("normalize"),
    S_INIT("not"),
    S_INIT("null"),
    S_INIT("numeric"),
    S_INIT("occurrences_regex"),
    S_INIT("octet_length"),
    S_INIT("of"),
    S_INIT("offset"),
    S_INIT("old"),
    S_INIT("omit"),
    S_INIT("on"),
    S_INIT("one"),
    S_INIT("only"),
    S_INIT("open"),
    S_INIT("or"),
    S_INIT("order"),
    S_INIT("out"),
    S_INIT("outer"),
    S_INIT("over"),
    S_INIT("overlaps"),
    S_INIT("overlay"),
    S_INIT("parameter"),
    S_INIT("partition"),
    S_INIT("pattern"),
    S_INIT("per"),
    S_INIT("percent"),
    S_INIT("period"),
    S_INIT("portion"),
    S_INIT("pragma"),
    S_INIT("precedes"),
    S_INIT("precision"),
    S_INIT("prepare"),
    S_INIT("primary"),
    S_INIT("procedure"),
    S_INIT("ptf"),
    S_INIT("range"),
    S_INIT("reads"),
    S_INIT("real"),
    S_INIT("recursive"),
    S_INIT("ref"),
    S_INIT("references"),
    S_INIT("referencing"),
    S_INIT("release"),
    S_INIT("result"),
    S_INIT("return"),
    S_INIT("returning"),
    S_INIT("returns"),
    S_INIT("revoke"),
    S_INIT("right"),
    S_INIT("rollback"),
    S_INIT("rollup"),
    S_INIT("row"),
    S_INIT("rows"),
    S_INIT("running"),
    S_INIT("savepoint"),
    S_INIT("scope"),
    S_INIT("scroll"),
    S_INIT("search"),
    S_INIT("second"),
    S_INIT("seek"),
    S_INIT("select"),
    S_INIT("sensitive"),
    S_INIT("session_user"),
    S_INIT("set"),
    S_INIT("show"),
    S_INIT("similar"),
    S_INIT("skip"),
    S_INIT("smallint"),
    S_INIT("some"),
    S_INIT("specific"),
    S_INIT("specifictype"),
    S_INIT("sql"),
    S_INIT("sqlexception"),
    S_INIT("sqlstate"),
    S_INIT("sqlwarning"),
    S_INIT("start"),
    S_INIT("static"),
    S_INIT("submultiset"),
    S_INIT("subset"),
    S_INIT("succeeds"),
    S_INIT("symmetric"),
    S_INIT("system"),
    S_INIT("system_time"),
    S_INIT("system_user"),
    S_INIT("table"),
    S_INIT("tablesample"),
    S_INIT("then"),
    S_INIT("time"),
    S_INIT("timestamp"),
    S_INIT("timezone_hour"),
    S_INIT("timezone_minute"),
    S_INIT("to"),
    S_INIT("trailing"),
    S_INIT("transaction"),
    S_INIT("translation"),
    S_INIT("trigger"),
    S_INIT("true"),
    S_INIT("truncate"),
    S_INIT("uescape"),
    S_INIT("union"),
    S_INIT("unique"),
    S_INIT("unknown"),
    S_INIT("update"),
    S_INIT("user"),
    S_INIT("using"),
    S_INIT("value"),
    S_INIT("values"),
    S_INIT("varbinary"),
    S_INIT("varchar"),
    S_INIT("varying"),
    S_INIT("versioning"),
    S_INIT("view"),
    S_INIT("when"),
    S_INIT("whenever"),
    S_INIT("where"),
    S_INIT("window"),
    S_INIT("with"),
    S_INIT("within"),
    S_INIT("without"),
    S_INIT("year")};
static const Bytes HL_SQL_TYPES[] = {S_INIT("avg"), S_INIT("count"),
                                     S_INIT("max"), S_INIT("min"),
                                     S_INIT("sum"), S_INIT("text")};
static const Bytes HL_TOML_LITERALS[] = {S_INIT("false"), S_INIT("true")};
static const Bytes HL_X86ASM_KEYWORDS[] = {S_INIT("aaa"),
                                           S_INIT("aad"),
                                           S_INIT("aam"),
                                           S_INIT("aas"),
                                           S_INIT("adc"),
                                           S_INIT("adcx"),
                                           S_INIT("add"),
                                           S_INIT("addpd"),
                                           S_INIT("addps"),
                                           S_INIT("addsd"),
                                           S_INIT("addss"),
                                           S_INIT("addsubpd"),
                                           S_INIT("addsubps"),
                                           S_INIT("adox"),
                                           S_INIT("aesdec"),
                                           S_INIT("aesdeclast"),
                                           S_INIT("aesenc"),
                                           S_INIT("aesenclast"),
                                           S_INIT("aesimc"),
                                           S_INIT("aeskeygenassist"),
                                           S_INIT("and"),
                                           S_INIT("andn"),
                                           S_INIT("andnpd"),
                                           S_INIT("andnps"),
                                           S_INIT("andpd"),
                                           S_INIT("andps"),
                                           S_INIT("arpl"),
                                           S_INIT("bb0_reset"),
                                           S_INIT("bb1_reset"),
                                           S_INIT("bextr"),
                                           S_INIT("bits"),
                                           S_INIT("blcfill"),
                                           S_INIT("blci"),
                                           S_INIT("blcic"),
                                           S_INIT("blcmsk"),
                                           S_INIT("blcs"),
                                           S_INIT("blendpd"),
                                           S_INIT("blendps"),
                                           S_INIT("blendvpd"),
                                           S_INIT("blendvps"),
                                           S_INIT("blsfill"),
                                           S_INIT("blsi"),
                                           S_INIT("blsic"),
                                           S_INIT("blsmsk"),
                                           S_INIT("blsr"),
                                           S_INIT("bnd"),
                                           S_INIT("bndcl"),
                                           S_INIT("bndcn"),
                                           S_INIT("bndcu"),
                                           S_INIT("bndldx"),
                                           S_INIT("bndmk"),
                                           S_INIT("bndmov"),
                                           S_INIT("bndstx"),
                                           S_INIT("bound"),
                                           S_INIT("bsf"),
                                           S_INIT("bsr"),
                                           S_INIT("bswap"),
                                           S_INIT("bt"),
                                           S_INIT("btc"),
                                           S_INIT("btr"),
                                           S_INIT("bts"),
                                           S_INIT("bzhi"),
                                           S_INIT("call"),
                                           S_INIT("cbw"),
                                           S_INIT("cdq"),
                                           S_INIT("cdqe"),
                                           S_INIT("clac"),
                                           S_INIT("clc"),
                                           S_INIT("cld"),
                                           S_INIT("clflush"),
                                           S_INIT("clgi"),
                                           S_INIT("cli"),
                                           S_INIT("clts"),
                                           S_INIT("cmc"),
                                           S_INIT("cmova"),
                                           S_INIT("cmovae"),
                                           S_INIT("cmovb"),
                                           S_INIT("cmovbe"),
                                           S_INIT("cmovc"),
                                           S_INIT("cmove"),
                                           S_INIT("cmovg"),
                                           S_INIT("cmovge"),
                                           S_INIT("cmovl"),
                                           S_INIT("cmovle"),
                                           S_INIT("cmovna"),
                                           S_INIT("cmovnae"),
                                           S_INIT("cmovnb"),
                                           S_INIT("cmovnbe"),
                                           S_INIT("cmovnc"),
                                           S_INIT("cmovne"),
                                           S_INIT("cmovng"),
                                           S_INIT("cmovnge"),
                                           S_INIT("cmovnl"),
                                           S_INIT("cmovnle"),
                                           S_INIT("cmovno"),
                                           S_INIT("cmovnp"),
                                           S_INIT("cmovns"),
                                           S_INIT("cmovnz"),
                                           S_INIT("cmovo"),
                                           S_INIT("cmovp"),
                                           S_INIT("cmovpe"),
                                           S_INIT("cmovpo"),
                                           S_INIT("cmovs"),
                                           S_INIT("cmovz"),
                                           S_INIT("cmp"),
                                           S_INIT("cmpeqpd"),
                                           S_INIT("cmpeqps"),
                                           S_INIT("cmpeqsd"),
                                           S_INIT("cmpeqss"),
                                           S_INIT("cmplepd"),
                                           S_INIT("cmpleps"),
                                           S_INIT("cmplesd"),
                                           S_INIT("cmpless"),
                                           S_INIT("cmpltpd"),
                                           S_INIT("cmpltps"),
                                           S_INIT("cmpltsd"),
                                           S_INIT("cmpltss"),
                                           S_INIT("cmpneqpd"),
                                           S_INIT("cmpneqps"),
                                           S_INIT("cmpneqsd"),
                                           S_INIT("cmpneqss"),
                                           S_INIT("cmpnlepd"),
                                           S_INIT("cmpnleps"),
                                           S_INIT("cmpnlesd"),
                                           S_INIT("cmpnless"),
                                           S_INIT("cmpnltpd"),
                                           S_INIT("cmpnltps"),
                                           S_INIT("cmpnltsd"),
                                           S_INIT("cmpnltss"),
                                           S_INIT("cmpordpd"),
                                           S_INIT("cmpordps"),
                                           S_INIT("cmpordsd"),
                                           S_INIT("cmpordss"),
                                           S_INIT("cmppd"),
                                           S_INIT("cmpps"),
                                           S_INIT("cmpsb"),
                                           S_INIT("cmpsd"),
                                           S_INIT("cmpsq"),
                                           S_INIT("cmpss"),
                                           S_INIT("cmpsw"),
                                           S_INIT("cmpunordpd"),
                                           S_INIT("cmpunordps"),
                                           S_INIT("cmpunordsd"),
                                           S_INIT("cmpunordss"),
                                           S_INIT("cmpxchg"),
                                           S_INIT("cmpxchg16b"),
                                           S_INIT("cmpxchg486"),
                                           S_INIT("cmpxchg8b"),
                                           S_INIT("comisd"),
                                           S_INIT("comiss"),
                                           S_INIT("cpu"),
                                           S_INIT("cpu_read"),
                                           S_INIT("cpu_write"),
                                           S_INIT("cpuid"),
                                           S_INIT("cqo"),
                                           S_INIT("crc32"),
                                           S_INIT("cvtdq2pd"),
                                           S_INIT("cvtdq2ps"),
                                           S_INIT("cvtpd2dq"),
                                           S_INIT("cvtpd2pi"),
                                           S_INIT("cvtpd2ps"),
                                           S_INIT("cvtpi2pd"),
                                           S_INIT("cvtpi2ps"),
                                           S_INIT("cvtps2dq"),
                                           S_INIT("cvtps2pd"),
                                           S_INIT("cvtps2pi"),
                                           S_INIT("cvtsd2si"),
                                           S_INIT("cvtsd2ss"),
                                           S_INIT("cvtsi2sd"),
                                           S_INIT("cvtsi2ss"),
                                           S_INIT("cvtss2sd"),
                                           S_INIT("cvtss2si"),
                                           S_INIT("cvttpd2dq"),
                                           S_INIT("cvttpd2pi"),
                                           S_INIT("cvttps2dq"),
                                           S_INIT("cvttps2pi"),
                                           S_INIT("cvttsd2si"),
                                           S_INIT("cvttss2si"),
                                           S_INIT("cwd"),
                                           S_INIT("cwde"),
                                           S_INIT("daa"),
                                           S_INIT("das"),
                                           S_INIT("db"),
                                           S_INIT("dd"),
                                           S_INIT("dec"),
                                           S_INIT("default"),
                                           S_INIT("div"),
                                           S_INIT("divpd"),
                                           S_INIT("divps"),
                                           S_INIT("divsd"),
                                           S_INIT("divss"),
                                           S_INIT("dmint"),
                                           S_INIT("dppd"),
                                           S_INIT("dpps"),
                                           S_INIT("dq"),
                                           S_INIT("dw"),
                                           S_INIT("emms"),
                                           S_INIT("enter"),
                                           S_INIT("equ"),
                                           S_INIT("extern"),
                                           S_INIT("extractps"),
                                           S_INIT("extrq"),
                                           S_INIT("f2xm1"),
                                           S_INIT("fabs"),
                                           S_INIT("fadd"),
                                           S_INIT("faddp"),
                                           S_INIT("fbld"),
                                           S_INIT("fbstp"),
                                           S_INIT("fchs"),
                                           S_INIT("fclex"),
                                           S_INIT("fcmovb"),
                                           S_INIT("fcmovbe"),
                                           S_INIT("fcmove"),
                                           S_INIT("fcmovnb"),
                                           S_INIT("fcmovnbe"),
                                           S_INIT("fcmovne"),
                                           S_INIT("fcmovnu"),
                                           S_INIT("fcmovu"),
                                           S_INIT("fcom"),
                                           S_INIT("fcomi"),
                                           S_INIT("fcomip"),
                                           S_INIT("fcomp"),
                                           S_INIT("fcompp"),
                                           S_INIT("fcos"),
                                           S_INIT("fdecstp"),
                                           S_INIT("fdisi"),
                                           S_INIT("fdiv"),
                                           S_INIT("fdivp"),
                                           S_INIT("fdivr"),
                                           S_INIT("fdivrp"),
                                           S_INIT("femms"),
                                           S_INIT("feni"),
                                           S_INIT("ffree"),
                                           S_INIT("ffreep"),
                                           S_INIT("fiadd"),
                                           S_INIT("ficom"),
                                           S_INIT("ficomp"),
                                           S_INIT("fidiv"),
                                           S_INIT("fidivr"),
                                           S_INIT("fild"),
                                           S_INIT("fimul"),
                                           S_INIT("fincstp"),
                                           S_INIT("finit"),
                                           S_INIT("fist"),
                                           S_INIT("fistp"),
                                           S_INIT("fisttp"),
                                           S_INIT("fisub"),
                                           S_INIT("fisubr"),
                                           S_INIT("fld"),
                                           S_INIT("fld1"),
                                           S_INIT("fldcw"),
                                           S_INIT("fldenv"),
                                           S_INIT("fldl2e"),
                                           S_INIT("fldl2t"),
                                           S_INIT("fldlg2"),
                                           S_INIT("fldln2"),
                                           S_INIT("fldpi"),
                                           S_INIT("fldz"),
                                           S_INIT("fmul"),
                                           S_INIT("fmulp"),
                                           S_INIT("fnclex"),
                                           S_INIT("fndisi"),
                                           S_INIT("fneni"),
                                           S_INIT("fninit"),
                                           S_INIT("fnop"),
                                           S_INIT("fnsave"),
                                           S_INIT("fnstcw"),
                                           S_INIT("fnstenv"),
                                           S_INIT("fnstsw"),
                                           S_INIT("fpatan"),
                                           S_INIT("fprem"),
                                           S_INIT("fprem1"),
                                           S_INIT("fptan"),
                                           S_INIT("frndint"),
                                           S_INIT("frstor"),
                                           S_INIT("fsave"),
                                           S_INIT("fscale"),
                                           S_INIT("fsetpm"),
                                           S_INIT("fsin"),
                                           S_INIT("fsincos"),
                                           S_INIT("fsqrt"),
                                           S_INIT("fst"),
                                           S_INIT("fstcw"),
                                           S_INIT("fstenv"),
                                           S_INIT("fstp"),
                                           S_INIT("fstsw"),
                                           S_INIT("fsub"),
                                           S_INIT("fsubp"),
                                           S_INIT("fsubr"),
                                           S_INIT("fsubrp"),
                                           S_INIT("ftst"),
                                           S_INIT("fucom"),
                                           S_INIT("fucomi"),
                                           S_INIT("fucomip"),
                                           S_INIT("fucomp"),
                                           S_INIT("fucompp"),
                                           S_INIT("fwait"),
                                           S_INIT("fxam"),
                                           S_INIT("fxch"),
                                           S_INIT("fxrstor"),
                                           S_INIT("fxrstor64"),
                                           S_INIT("fxsave"),
                                           S_INIT("fxsave64"),
                                           S_INIT("fxtract"),
                                           S_INIT("fyl2x"),
                                           S_INIT("fyl2xp1"),
                                           S_INIT("getsec"),
                                           S_INIT("global"),
                                           S_INIT("haddpd"),
                                           S_INIT("haddps"),
                                           S_INIT("hint_nop0"),
                                           S_INIT("hint_nop1"),
                                           S_INIT("hint_nop10"),
                                           S_INIT("hint_nop11"),
                                           S_INIT("hint_nop12"),
                                           S_INIT("hint_nop13"),
                                           S_INIT("hint_nop14"),
                                           S_INIT("hint_nop15"),
                                           S_INIT("hint_nop16"),
                                           S_INIT("hint_nop17"),
                                           S_INIT("hint_nop18"),
                                           S_INIT("hint_nop19"),
                                           S_INIT("hint_nop2"),
                                           S_INIT("hint_nop20"),
                                           S_INIT("hint_nop21"),
                                           S_INIT("hint_nop22"),
                                           S_INIT("hint_nop23"),
                                           S_INIT("hint_nop24"),
                                           S_INIT("hint_nop25"),
                                           S_INIT("hint_nop26"),
                                           S_INIT("hint_nop27"),
                                           S_INIT("hint_nop28"),
                                           S_INIT("hint_nop29"),
                                           S_INIT("hint_nop3"),
                                           S_INIT("hint_nop30"),
                                           S_INIT("hint_nop31"),
                                           S_INIT("hint_nop32"),
                                           S_INIT("hint_nop33"),
                                           S_INIT("hint_nop34"),
                                           S_INIT("hint_nop35"),
                                           S_INIT("hint_nop36"),
                                           S_INIT("hint_nop37"),
                                           S_INIT("hint_nop38"),
                                           S_INIT("hint_nop39"),
                                           S_INIT("hint_nop4"),
                                           S_INIT("hint_nop40"),
                                           S_INIT("hint_nop41"),
                                           S_INIT("hint_nop42"),
                                           S_INIT("hint_nop43"),
                                           S_INIT("hint_nop44"),
                                           S_INIT("hint_nop45"),
                                           S_INIT("hint_nop46"),
                                           S_INIT("hint_nop47"),
                                           S_INIT("hint_nop48"),
                                           S_INIT("hint_nop49"),
                                           S_INIT("hint_nop5"),
                                           S_INIT("hint_nop50"),
                                           S_INIT("hint_nop51"),
                                           S_INIT("hint_nop52"),
                                           S_INIT("hint_nop53"),
                                           S_INIT("hint_nop54"),
                                           S_INIT("hint_nop55"),
                                           S_INIT("hint_nop56"),
                                           S_INIT("hint_nop57"),
                                           S_INIT("hint_nop58"),
                                           S_INIT("hint_nop59"),
                                           S_INIT("hint_nop6"),
                                           S_INIT("hint_nop60"),
                                           S_INIT("hint_nop61"),
                                           S_INIT("hint_nop62"),
                                           S_INIT("hint_nop63"),
                                           S_INIT("hint_nop7"),
                                           S_INIT("hint_nop8"),
                                           S_INIT("hint_nop9"),
                                           S_INIT("hlt"),
                                           S_INIT("hsubpd"),
                                           S_INIT("hsubps"),
                                           S_INIT("ibts"),
                                           S_INIT("icebp"),
                                           S_INIT("idiv"),
                                           S_INIT("imul"),
                                           S_INIT("in"),
                                           S_INIT("inc"),
                                           S_INIT("incbin"),
                                           S_INIT("insb"),
                                           S_INIT("insd"),
                                           S_INIT("insertps"),
                                           S_INIT("insertq"),
                                           S_INIT("insw"),
                                           S_INIT("int"),
                                           S_INIT("int01"),
                                           S_INIT("int03"),
                                           S_INIT("int1"),
                                           S_INIT("int3"),
                                           S_INIT("into"),
                                           S_INIT("invd"),
                                           S_INIT("invept"),
                                           S_INIT("invlpg"),
                                           S_INIT("invlpga"),
                                           S_INIT("invpcid"),
                                           S_INIT("invvpid"),
                                           S_INIT("iret"),
                                           S_INIT("iretd"),
                                           S_INIT("iretq"),
                                           S_INIT("iretw"),
                                           S_INIT("ja"),
                                           S_INIT("jae"),
                                           S_INIT("jb"),
                                           S_INIT("jbe"),
                                           S_INIT("jc"),
                                           S_INIT("jcxz"),
                                           S_INIT("je"),
                                           S_INIT("jecxz"),
                                           S_INIT("jg"),
                                           S_INIT("jge"),
                                           S_INIT("jl"),
                                           S_INIT("jle"),
                                           S_INIT("jmp"),
                                           S_INIT("jmpe"),
                                           S_INIT("jna"),
                                           S_INIT("jnae"),
                                           S_INIT("jnb"),
                                           S_INIT("jnbe"),
                                           S_INIT("jnc"),
                                           S_INIT("jne"),
                                           S_INIT("jng"),
                                           S_INIT("jnge"),
                                           S_INIT("jnl"),
                                           S_INIT("jnle"),
                                           S_INIT("jno"),
                                           S_INIT("jnp"),
                                           S_INIT("jns"),
                                           S_INIT("jnz"),
                                           S_INIT("jo"),
                                           S_INIT("jp"),
                                           S_INIT("jpe"),
                                           S_INIT("jpo"),
                                           S_INIT("jrcxz"),
                                           S_INIT("js"),
                                           S_INIT("jz"),
                                           S_INIT("kandnw"),
                                           S_INIT("kandw"),
                                           S_INIT("kmovw"),
                                           S_INIT("knotw"),
                                           S_INIT("kortestw"),
                                           S_INIT("korw"),
                                           S_INIT("kshiftlw"),
                                           S_INIT("kshiftrw"),
                                           S_INIT("kunpckbw"),
                                           S_INIT("kxnorw"),
                                           S_INIT("kxorw"),
                                           S_INIT("lahf"),
                                           S_INIT("lar"),
                                           S_INIT("lddqu"),
                                           S_INIT("ldmxcsr"),
                                           S_INIT("lds"),
                                           S_INIT("lea"),
                                           S_INIT("leave"),
                                           S_INIT("les"),
                                           S_INIT("lfence"),
                                           S_INIT("lfs"),
                                           S_INIT("lgdt"),
                                           S_INIT("lgs"),
                                           S_INIT("lidt"),
                                           S_INIT("lldt"),
                                           S_INIT("llwpcb"),
                                           S_INIT("lmsw"),
                                           S_INIT("loadall"),
                                           S_INIT("loadall286"),
                                           S_INIT("lock"),
                                           S_INIT("lodsb"),
                                           S_INIT("lodsd"),
                                           S_INIT("lodsq"),
                                           S_INIT("lodsw"),
                                           S_INIT("loop"),
                                           S_INIT("loope"),
                                           S_INIT("loopne"),
                                           S_INIT("loopnz"),
                                           S_INIT("loopz"),
                                           S_INIT("lsl"),
                                           S_INIT("lss"),
                                           S_INIT("ltr"),
                                           S_INIT("lwpins"),
                                           S_INIT("lwpval"),
                                           S_INIT("lzcnt"),
                                           S_INIT("maskmovdqu"),
                                           S_INIT("maskmovq"),
                                           S_INIT("maxpd"),
                                           S_INIT("maxps"),
                                           S_INIT("maxsd"),
                                           S_INIT("maxss"),
                                           S_INIT("mfence"),
                                           S_INIT("minpd"),
                                           S_INIT("minps"),
                                           S_INIT("minsd"),
                                           S_INIT("minss"),
                                           S_INIT("monitor"),
                                           S_INIT("montmul"),
                                           S_INIT("mov"),
                                           S_INIT("movapd"),
                                           S_INIT("movaps"),
                                           S_INIT("movbe"),
                                           S_INIT("movd"),
                                           S_INIT("movddup"),
                                           S_INIT("movdq2q"),
                                           S_INIT("movdqa"),
                                           S_INIT("movdqu"),
                                           S_INIT("movhlps"),
                                           S_INIT("movhpd"),
                                           S_INIT("movhps"),
                                           S_INIT("movlhps"),
                                           S_INIT("movlpd"),
                                           S_INIT("movlps"),
                                           S_INIT("movmskpd"),
                                           S_INIT("movmskps"),
                                           S_INIT("movntdq"),
                                           S_INIT("movntdqa"),
                                           S_INIT("movnti"),
                                           S_INIT("movntpd"),
                                           S_INIT("movntps"),
                                           S_INIT("movntq"),
                                           S_INIT("movntsd"),
                                           S_INIT("movntss"),
                                           S_INIT("movq"),
                                           S_INIT("movq2dq"),
                                           S_INIT("movsb"),
                                           S_INIT("movsd"),
                                           S_INIT("movshdup"),
                                           S_INIT("movsldup"),
                                           S_INIT("movsq"),
                                           S_INIT("movss"),
                                           S_INIT("movsw"),
                                           S_INIT("movsx"),
                                           S_INIT("movsxd"),
                                           S_INIT("movupd"),
                                           S_INIT("movups"),
                                           S_INIT("movzx"),
                                           S_INIT("mpsadbw"),
                                           S_INIT("mul"),
                                           S_INIT("mulpd"),
                                           S_INIT("mulps"),
                                           S_INIT("mulsd"),
                                           S_INIT("mulss"),
                                           S_INIT("mulx"),
                                           S_INIT("mwait"),
                                           S_INIT("neg"),
                                           S_INIT("nobnd"),
                                           S_INIT("nop"),
                                           S_INIT("not"),
                                           S_INIT("or"),
                                           S_INIT("orpd"),
                                           S_INIT("orps"),
                                           S_INIT("out"),
                                           S_INIT("outsb"),
                                           S_INIT("outsd"),
                                           S_INIT("outsw"),
                                           S_INIT("pabsb"),
                                           S_INIT("pabsd"),
                                           S_INIT("pabsw"),
                                           S_INIT("packssdw"),
                                           S_INIT("packsswb"),
                                           S_INIT("packusdw"),
                                           S_INIT("packuswb"),
                                           S_INIT("paddb"),
                                           S_INIT("paddd"),
                                           S_INIT("paddq"),
                                           S_INIT("paddsb"),
                                           S_INIT("paddsiw"),
                                           S_INIT("paddsw"),
                                           S_INIT("paddusb"),
                                           S_INIT("paddusw"),
                                           S_INIT("paddw"),
                                           S_INIT("palignr"),
                                           S_INIT("pand"),
                                           S_INIT("pandn"),
                                           S_INIT("pause"),
                                           S_INIT("paveb"),
                                           S_INIT("pavgb"),
                                           S_INIT("pavgusb"),
                                           S_INIT("pavgw"),
                                           S_INIT("pblendvb"),
                                           S_INIT("pblendw"),
                                           S_INIT("pclmulhqhqdq"),
                                           S_INIT("pclmulhqlqdq"),
                                           S_INIT("pclmullqhqdq"),
                                           S_INIT("pclmullqlqdq"),
                                           S_INIT("pclmulqdq"),
                                           S_INIT("pcmpeqb"),
                                           S_INIT("pcmpeqd"),
                                           S_INIT("pcmpeqq"),
                                           S_INIT("pcmpeqw"),
                                           S_INIT("pcmpestri"),
                                           S_INIT("pcmpestrm"),
                                           S_INIT("pcmpgtb"),
                                           S_INIT("pcmpgtd"),
                                           S_INIT("pcmpgtq"),
                                           S_INIT("pcmpgtw"),
                                           S_INIT("pcmpistri"),
                                           S_INIT("pcmpistrm"),
                                           S_INIT("pdep"),
                                           S_INIT("pdistib"),
                                           S_INIT("pext"),
                                           S_INIT("pextrb"),
                                           S_INIT("pextrd"),
                                           S_INIT("pextrq"),
                                           S_INIT("pextrw"),
                                           S_INIT("pf2id"),
                                           S_INIT("pf2iw"),
                                           S_INIT("pfacc"),
                                           S_INIT("pfadd"),
                                           S_INIT("pfcmpeq"),
                                           S_INIT("pfcmpge"),
                                           S_INIT("pfcmpgt"),
                                           S_INIT("pfmax"),
                                           S_INIT("pfmin"),
                                           S_INIT("pfmul"),
                                           S_INIT("pfnacc"),
                                           S_INIT("pfpnacc"),
                                           S_INIT("pfrcp"),
                                           S_INIT("pfrcpit1"),
                                           S_INIT("pfrcpit2"),
                                           S_INIT("pfrcpv"),
                                           S_INIT("pfrsqit1"),
                                           S_INIT("pfrsqrt"),
                                           S_INIT("pfrsqrtv"),
                                           S_INIT("pfsub"),
                                           S_INIT("pfsubr"),
                                           S_INIT("phaddd"),
                                           S_INIT("phaddsw"),
                                           S_INIT("phaddw"),
                                           S_INIT("phminposuw"),
                                           S_INIT("phsubd"),
                                           S_INIT("phsubsw"),
                                           S_INIT("phsubw"),
                                           S_INIT("pi2fd"),
                                           S_INIT("pi2fw"),
                                           S_INIT("pinsrb"),
                                           S_INIT("pinsrd"),
                                           S_INIT("pinsrq"),
                                           S_INIT("pinsrw"),
                                           S_INIT("pmachriw"),
                                           S_INIT("pmaddubsw"),
                                           S_INIT("pmaddwd"),
                                           S_INIT("pmagw"),
                                           S_INIT("pmaxsb"),
                                           S_INIT("pmaxsd"),
                                           S_INIT("pmaxsw"),
                                           S_INIT("pmaxub"),
                                           S_INIT("pmaxud"),
                                           S_INIT("pmaxuw"),
                                           S_INIT("pminsb"),
                                           S_INIT("pminsd"),
                                           S_INIT("pminsw"),
                                           S_INIT("pminub"),
                                           S_INIT("pminud"),
                                           S_INIT("pminuw"),
                                           S_INIT("pmovmskb"),
                                           S_INIT("pmovsxbd"),
                                           S_INIT("pmovsxbq"),
                                           S_INIT("pmovsxbw"),
                                           S_INIT("pmovsxdq"),
                                           S_INIT("pmovsxwd"),
                                           S_INIT("pmovsxwq"),
                                           S_INIT("pmovzxbd"),
                                           S_INIT("pmovzxbq"),
                                           S_INIT("pmovzxbw"),
                                           S_INIT("pmovzxdq"),
                                           S_INIT("pmovzxwd"),
                                           S_INIT("pmovzxwq"),
                                           S_INIT("pmuldq"),
                                           S_INIT("pmulhriw"),
                                           S_INIT("pmulhrsw"),
                                           S_INIT("pmulhrwa"),
                                           S_INIT("pmulhrwc"),
                                           S_INIT("pmulhuw"),
                                           S_INIT("pmulhw"),
                                           S_INIT("pmulld"),
                                           S_INIT("pmullw"),
                                           S_INIT("pmuludq"),
                                           S_INIT("pmvgezb"),
                                           S_INIT("pmvlzb"),
                                           S_INIT("pmvnzb"),
                                           S_INIT("pmvzb"),
                                           S_INIT("pop"),
                                           S_INIT("popa"),
                                           S_INIT("popad"),
                                           S_INIT("popaw"),
                                           S_INIT("popcnt"),
                                           S_INIT("popf"),
                                           S_INIT("popfd"),
                                           S_INIT("popfq"),
                                           S_INIT("popfw"),
                                           S_INIT("por"),
                                           S_INIT("prefetch"),
                                           S_INIT("prefetchnta"),
                                           S_INIT("prefetcht0"),
                                           S_INIT("prefetcht1"),
                                           S_INIT("prefetcht2"),
                                           S_INIT("prefetchw"),
                                           S_INIT("prefetchwt1"),
                                           S_INIT("psadbw"),
                                           S_INIT("pshufb"),
                                           S_INIT("pshufd"),
                                           S_INIT("pshufhw"),
                                           S_INIT("pshuflw"),
                                           S_INIT("pshufw"),
                                           S_INIT("psignb"),
                                           S_INIT("psignd"),
                                           S_INIT("psignw"),
                                           S_INIT("pslld"),
                                           S_INIT("pslldq"),
                                           S_INIT("psllq"),
                                           S_INIT("psllw"),
                                           S_INIT("psrad"),
                                           S_INIT("psraw"),
                                           S_INIT("psrld"),
                                           S_INIT("psrldq"),
                                           S_INIT("psrlq"),
                                           S_INIT("psrlw"),
                                           S_INIT("psubb"),
                                           S_INIT("psubd"),
                                           S_INIT("psubq"),
                                           S_INIT("psubsb"),
                                           S_INIT("psubsiw"),
                                           S_INIT("psubsw"),
                                           S_INIT("psubusb"),
                                           S_INIT("psubusw"),
                                           S_INIT("psubw"),
                                           S_INIT("pswapd"),
                                           S_INIT("ptest"),
                                           S_INIT("punpckhbw"),
                                           S_INIT("punpckhdq"),
                                           S_INIT("punpckhqdq"),
                                           S_INIT("punpckhwd"),
                                           S_INIT("punpcklbw"),
                                           S_INIT("punpckldq"),
                                           S_INIT("punpcklqdq"),
                                           S_INIT("punpcklwd"),
                                           S_INIT("push"),
                                           S_INIT("pusha"),
                                           S_INIT("pushad"),
                                           S_INIT("pushaw"),
                                           S_INIT("pushf"),
                                           S_INIT("pushfd"),
                                           S_INIT("pushfq"),
                                           S_INIT("pushfw"),
                                           S_INIT("pxor"),
                                           S_INIT("rcl"),
                                           S_INIT("rcpps"),
                                           S_INIT("rcpss"),
                                           S_INIT("rcr"),
                                           S_INIT("rdfsbase"),
                                           S_INIT("rdgsbase"),
                                           S_INIT("rdm"),
                                           S_INIT("rdmsr"),
                                           S_INIT("rdpmc"),
                                           S_INIT("rdrand"),
                                           S_INIT("rdseed"),
                                           S_INIT("rdshr"),
                                           S_INIT("rdtsc"),
                                           S_INIT("rdtscp"),
                                           S_INIT("rep"),
                                           S_INIT("repe"),
                                           S_INIT("repne"),
                                           S_INIT("repnz"),
                                           S_INIT("repz"),
                                           S_INIT("resb"),
                                           S_INIT("resd"),
                                           S_INIT("resq"),
                                           S_INIT("resw"),
                                           S_INIT("ret"),
                                           S_INIT("retf"),
                                           S_INIT("retn"),
                                           S_INIT("rol"),
                                           S_INIT("ror"),
                                           S_INIT("rorx"),
                                           S_INIT("roundpd"),
                                           S_INIT("roundps"),
                                           S_INIT("roundsd"),
                                           S_INIT("roundss"),
                                           S_INIT("rsdc"),
                                           S_INIT("rsldt"),
                                           S_INIT("rsm"),
                                           S_INIT("rsqrtps"),
                                           S_INIT("rsqrtss"),
                                           S_INIT("rsts"),
                                           S_INIT("sahf"),
                                           S_INIT("sal"),
                                           S_INIT("salc"),
                                           S_INIT("sar"),
                                           S_INIT("sarx"),
                                           S_INIT("sbb"),
                                           S_INIT("scasb"),
                                           S_INIT("scasd"),
                                           S_INIT("scasq"),
                                           S_INIT("scasw"),
                                           S_INIT("section"),
                                           S_INIT("seta"),
                                           S_INIT("setae"),
                                           S_INIT("setb"),
                                           S_INIT("setbe"),
                                           S_INIT("setcset"),
                                           S_INIT("sete"),
                                           S_INIT("setg"),
                                           S_INIT("setge"),
                                           S_INIT("setl"),
                                           S_INIT("setle"),
                                           S_INIT("setna"),
                                           S_INIT("setnae"),
                                           S_INIT("setnb"),
                                           S_INIT("setnbe"),
                                           S_INIT("setnc"),
                                           S_INIT("setne"),
                                           S_INIT("setng"),
                                           S_INIT("setnge"),
                                           S_INIT("setnl"),
                                           S_INIT("setnle"),
                                           S_INIT("setno"),
                                           S_INIT("setnp"),
                                           S_INIT("setns"),
                                           S_INIT("setnz"),
                                           S_INIT("seto"),
                                           S_INIT("setp"),
                                           S_INIT("setpe"),
                                           S_INIT("setpo"),
                                           S_INIT("sets"),
                                           S_INIT("setz"),
                                           S_INIT("sfence"),
                                           S_INIT("sgdt"),
                                           S_INIT("sha1msg1"),
                                           S_INIT("sha1msg2"),
                                           S_INIT("sha1nexte"),
                                           S_INIT("sha1rnds4"),
                                           S_INIT("sha256msg1"),
                                           S_INIT("sha256msg2"),
                                           S_INIT("sha256rnds2"),
                                           S_INIT("shl"),
                                           S_INIT("shld"),
                                           S_INIT("shlx"),
                                           S_INIT("shr"),
                                           S_INIT("shrd"),
                                           S_INIT("shrx"),
                                           S_INIT("shufpd"),
                                           S_INIT("shufps"),
                                           S_INIT("sidt"),
                                           S_INIT("skinit"),
                                           S_INIT("sldt"),
                                           S_INIT("slwpcb"),
                                           S_INIT("smi"),
                                           S_INIT("smint"),
                                           S_INIT("smintold"),
                                           S_INIT("smsw"),
                                           S_INIT("sqrtpd"),
                                           S_INIT("sqrtps"),
                                           S_INIT("sqrtsd"),
                                           S_INIT("sqrtss"),
                                           S_INIT("stac"),
                                           S_INIT("stc"),
                                           S_INIT("std"),
                                           S_INIT("stgi"),
                                           S_INIT("sti"),
                                           S_INIT("stmxcsr"),
                                           S_INIT("stosb"),
                                           S_INIT("stosd"),
                                           S_INIT("stosq"),
                                           S_INIT("stosw"),
                                           S_INIT("str"),
                                           S_INIT("sub"),
                                           S_INIT("subpd"),
                                           S_INIT("subps"),
                                           S_INIT("subsd"),
                                           S_INIT("subss"),
                                           S_INIT("svdc"),
                                           S_INIT("svldt"),
                                           S_INIT("svts"),
                                           S_INIT("swapgs"),
                                           S_INIT("syscall"),
                                           S_INIT("sysenter"),
                                           S_INIT("sysexit"),
                                           S_INIT("sysret"),
                                           S_INIT("t1mskc"),
                                           S_INIT("test"),
                                           S_INIT("times"),
                                           S_INIT("tzcnt"),
                                           S_INIT("tzmsk"),
                                           S_INIT("ucomisd"),
                                           S_INIT("ucomiss"),
                                           S_INIT("ud0"),
                                           S_INIT("ud1"),
                                           S_INIT("ud2"),
                                           S_INIT("ud2a"),
                                           S_INIT("ud2b"),
                                           S_INIT("umov"),
                                           S_INIT("unpckhpd"),
                                           S_INIT("unpckhps"),
                                           S_INIT("unpcklpd"),
                                           S_INIT("unpcklps"),
                                           S_INIT("vaddpd"),
                                           S_INIT("vaddps"),
                                           S_INIT("vaddsd"),
                                           S_INIT("vaddss"),
                                           S_INIT("vaddsubpd"),
                                           S_INIT("vaddsubps"),
                                           S_INIT("vaesdec"),
                                           S_INIT("vaesdeclast"),
                                           S_INIT("vaesenc"),
                                           S_INIT("vaesenclast"),
                                           S_INIT("vaesimc"),
                                           S_INIT("vaeskeygenassist"),
                                           S_INIT("valignd"),
                                           S_INIT("valignq"),
                                           S_INIT("vandnpd"),
                                           S_INIT("vandnps"),
                                           S_INIT("vandpd"),
                                           S_INIT("vandps"),
                                           S_INIT("vblendmpd"),
                                           S_INIT("vblendmps"),
                                           S_INIT("vblendpd"),
                                           S_INIT("vblendps"),
                                           S_INIT("vblendvpd"),
                                           S_INIT("vblendvps"),
                                           S_INIT("vbroadcastf128"),
                                           S_INIT("vbroadcastf32x4"),
                                           S_INIT("vbroadcastf64x4"),
                                           S_INIT("vbroadcasti128"),
                                           S_INIT("vbroadcasti32x4"),
                                           S_INIT("vbroadcasti64x4"),
                                           S_INIT("vbroadcastsd"),
                                           S_INIT("vbroadcastss"),
                                           S_INIT("vcmpeq_ospd"),
                                           S_INIT("vcmpeq_osps"),
                                           S_INIT("vcmpeq_ossd"),
                                           S_INIT("vcmpeq_osss"),
                                           S_INIT("vcmpeq_uqpd"),
                                           S_INIT("vcmpeq_uqps"),
                                           S_INIT("vcmpeq_uqsd"),
                                           S_INIT("vcmpeq_uqss"),
                                           S_INIT("vcmpeq_uspd"),
                                           S_INIT("vcmpeq_usps"),
                                           S_INIT("vcmpeq_ussd"),
                                           S_INIT("vcmpeq_usss"),
                                           S_INIT("vcmpeqpd"),
                                           S_INIT("vcmpeqps"),
                                           S_INIT("vcmpeqsd"),
                                           S_INIT("vcmpeqss"),
                                           S_INIT("vcmpfalse_oqpd"),
                                           S_INIT("vcmpfalse_oqps"),
                                           S_INIT("vcmpfalse_oqsd"),
                                           S_INIT("vcmpfalse_oqss"),
                                           S_INIT("vcmpfalse_ospd"),
                                           S_INIT("vcmpfalse_osps"),
                                           S_INIT("vcmpfalse_ossd"),
                                           S_INIT("vcmpfalse_osss"),
                                           S_INIT("vcmpfalsepd"),
                                           S_INIT("vcmpfalseps"),
                                           S_INIT("vcmpfalsesd"),
                                           S_INIT("vcmpfalsess"),
                                           S_INIT("vcmpge_oqpd"),
                                           S_INIT("vcmpge_oqps"),
                                           S_INIT("vcmpge_oqsd"),
                                           S_INIT("vcmpge_oqss"),
                                           S_INIT("vcmpge_ospd"),
                                           S_INIT("vcmpge_osps"),
                                           S_INIT("vcmpge_ossd"),
                                           S_INIT("vcmpge_osss"),
                                           S_INIT("vcmpgepd"),
                                           S_INIT("vcmpgeps"),
                                           S_INIT("vcmpgesd"),
                                           S_INIT("vcmpgess"),
                                           S_INIT("vcmpgt_oqpd"),
                                           S_INIT("vcmpgt_oqps"),
                                           S_INIT("vcmpgt_oqsd"),
                                           S_INIT("vcmpgt_oqss"),
                                           S_INIT("vcmpgt_ospd"),
                                           S_INIT("vcmpgt_osps"),
                                           S_INIT("vcmpgt_ossd"),
                                           S_INIT("vcmpgt_osss"),
                                           S_INIT("vcmpgtpd"),
                                           S_INIT("vcmpgtps"),
                                           S_INIT("vcmpgtsd"),
                                           S_INIT("vcmpgtss"),
                                           S_INIT("vcmple_oqpd"),
                                           S_INIT("vcmple_oqps"),
                                           S_INIT("vcmple_oqsd"),
                                           S_INIT("vcmple_oqss"),
                                           S_INIT("vcmple_ospd"),
                                           S_INIT("vcmple_osps"),
                                           S_INIT("vcmple_ossd"),
                                           S_INIT("vcmple_osss"),
                                           S_INIT("vcmplepd"),
                                           S_INIT("vcmpleps"),
                                           S_INIT("vcmplesd"),
                                           S_INIT("vcmpless"),
                                           S_INIT("vcmplt_oqpd"),
                                           S_INIT("vcmplt_oqps"),
                                           S_INIT("vcmplt_oqsd"),
                                           S_INIT("vcmplt_oqss"),
                                           S_INIT("vcmplt_ospd"),
                                           S_INIT("vcmplt_osps"),
                                           S_INIT("vcmplt_ossd"),
                                           S_INIT("vcmplt_osss"),
                                           S_INIT("vcmpltpd"),
                                           S_INIT("vcmpltps"),
                                           S_INIT("vcmpltsd"),
                                           S_INIT("vcmpltss"),
                                           S_INIT("vcmpneq_oqpd"),
                                           S_INIT("vcmpneq_oqps"),
                                           S_INIT("vcmpneq_oqsd"),
                                           S_INIT("vcmpneq_oqss"),
                                           S_INIT("vcmpneq_ospd"),
                                           S_INIT("vcmpneq_osps"),
                                           S_INIT("vcmpneq_ossd"),
                                           S_INIT("vcmpneq_osss"),
                                           S_INIT("vcmpneq_uqpd"),
                                           S_INIT("vcmpneq_uqps"),
                                           S_INIT("vcmpneq_uqsd"),
                                           S_INIT("vcmpneq_uqss"),
                                           S_INIT("vcmpneq_uspd"),
                                           S_INIT("vcmpneq_usps"),
                                           S_INIT("vcmpneq_ussd"),
                                           S_INIT("vcmpneq_usss"),
                                           S_INIT("vcmpneqpd"),
                                           S_INIT("vcmpneqps"),
                                           S_INIT("vcmpneqsd"),
                                           S_INIT("vcmpneqss"),
                                           S_INIT("vcmpnge_uqpd"),
                                           S_INIT("vcmpnge_uqps"),
                                           S_INIT("vcmpnge_uqsd"),
                                           S_INIT("vcmpnge_uqss"),
                                           S_INIT("vcmpnge_uspd"),
                                           S_INIT("vcmpnge_usps"),
                                           S_INIT("vcmpnge_ussd"),
                                           S_INIT("vcmpnge_usss"),
                                           S_INIT("vcmpngepd"),
                                           S_INIT("vcmpngeps"),
                                           S_INIT("vcmpngesd"),
                                           S_INIT("vcmpngess"),
                                           S_INIT("vcmpngt_uqpd"),
                                           S_INIT("vcmpngt_uqps"),
                                           S_INIT("vcmpngt_uqsd"),
                                           S_INIT("vcmpngt_uqss"),
                                           S_INIT("vcmpngt_uspd"),
                                           S_INIT("vcmpngt_usps"),
                                           S_INIT("vcmpngt_ussd"),
                                           S_INIT("vcmpngt_usss"),
                                           S_INIT("vcmpngtpd"),
                                           S_INIT("vcmpngtps"),
                                           S_INIT("vcmpngtsd"),
                                           S_INIT("vcmpngtss"),
                                           S_INIT("vcmpnle_uqpd"),
                                           S_INIT("vcmpnle_uqps"),
                                           S_INIT("vcmpnle_uqsd"),
                                           S_INIT("vcmpnle_uqss"),
                                           S_INIT("vcmpnle_uspd"),
                                           S_INIT("vcmpnle_usps"),
                                           S_INIT("vcmpnle_ussd"),
                                           S_INIT("vcmpnle_usss"),
                                           S_INIT("vcmpnlepd"),
                                           S_INIT("vcmpnleps"),
                                           S_INIT("vcmpnlesd"),
                                           S_INIT("vcmpnless"),
                                           S_INIT("vcmpnlt_uqpd"),
                                           S_INIT("vcmpnlt_uqps"),
                                           S_INIT("vcmpnlt_uqsd"),
                                           S_INIT("vcmpnlt_uqss"),
                                           S_INIT("vcmpnlt_uspd"),
                                           S_INIT("vcmpnlt_usps"),
                                           S_INIT("vcmpnlt_ussd"),
                                           S_INIT("vcmpnlt_usss"),
                                           S_INIT("vcmpnltpd"),
                                           S_INIT("vcmpnltps"),
                                           S_INIT("vcmpnltsd"),
                                           S_INIT("vcmpnltss"),
                                           S_INIT("vcmpord_qpd"),
                                           S_INIT("vcmpord_qps"),
                                           S_INIT("vcmpord_qsd"),
                                           S_INIT("vcmpord_qss"),
                                           S_INIT("vcmpord_spd"),
                                           S_INIT("vcmpord_sps"),
                                           S_INIT("vcmpord_ssd"),
                                           S_INIT("vcmpord_sss"),
                                           S_INIT("vcmpordpd"),
                                           S_INIT("vcmpordps"),
                                           S_INIT("vcmpordsd"),
                                           S_INIT("vcmpordss"),
                                           S_INIT("vcmppd"),
                                           S_INIT("vcmpps"),
                                           S_INIT("vcmpsd"),
                                           S_INIT("vcmpss"),
                                           S_INIT("vcmptrue_uqpd"),
                                           S_INIT("vcmptrue_uqps"),
                                           S_INIT("vcmptrue_uqsd"),
                                           S_INIT("vcmptrue_uqss"),
                                           S_INIT("vcmptrue_uspd"),
                                           S_INIT("vcmptrue_usps"),
                                           S_INIT("vcmptrue_ussd"),
                                           S_INIT("vcmptrue_usss"),
                                           S_INIT("vcmptruepd"),
                                           S_INIT("vcmptrueps"),
                                           S_INIT("vcmptruesd"),
                                           S_INIT("vcmptruess"),
                                           S_INIT("vcmpunord_qpd"),
                                           S_INIT("vcmpunord_qps"),
                                           S_INIT("vcmpunord_qsd"),
                                           S_INIT("vcmpunord_qss"),
                                           S_INIT("vcmpunord_spd"),
                                           S_INIT("vcmpunord_sps"),
                                           S_INIT("vcmpunord_ssd"),
                                           S_INIT("vcmpunord_sss"),
                                           S_INIT("vcmpunordpd"),
                                           S_INIT("vcmpunordps"),
                                           S_INIT("vcmpunordsd"),
                                           S_INIT("vcmpunordss"),
                                           S_INIT("vcomisd"),
                                           S_INIT("vcomiss"),
                                           S_INIT("vcompresspd"),
                                           S_INIT("vcompressps"),
                                           S_INIT("vcvtdq2pd"),
                                           S_INIT("vcvtdq2ps"),
                                           S_INIT("vcvtpd2dq"),
                                           S_INIT("vcvtpd2ps"),
                                           S_INIT("vcvtpd2udq"),
                                           S_INIT("vcvtph2ps"),
                                           S_INIT("vcvtps2dq"),
                                           S_INIT("vcvtps2pd"),
                                           S_INIT("vcvtps2ph"),
                                           S_INIT("vcvtps2udq"),
                                           S_INIT("vcvtsd2si"),
                                           S_INIT("vcvtsd2ss"),
                                           S_INIT("vcvtsd2usi"),
                                           S_INIT("vcvtsi2sd"),
                                           S_INIT("vcvtsi2ss"),
                                           S_INIT("vcvtss2sd"),
                                           S_INIT("vcvtss2si"),
                                           S_INIT("vcvtss2usi"),
                                           S_INIT("vcvttpd2dq"),
                                           S_INIT("vcvttpd2udq"),
                                           S_INIT("vcvttps2dq"),
                                           S_INIT("vcvttps2udq"),
                                           S_INIT("vcvttsd2si"),
                                           S_INIT("vcvttsd2usi"),
                                           S_INIT("vcvttss2si"),
                                           S_INIT("vcvttss2usi"),
                                           S_INIT("vcvtudq2pd"),
                                           S_INIT("vcvtudq2ps"),
                                           S_INIT("vcvtusi2sd"),
                                           S_INIT("vcvtusi2ss"),
                                           S_INIT("vdivpd"),
                                           S_INIT("vdivps"),
                                           S_INIT("vdivsd"),
                                           S_INIT("vdivss"),
                                           S_INIT("vdppd"),
                                           S_INIT("vdpps"),
                                           S_INIT("verr"),
                                           S_INIT("verw"),
                                           S_INIT("vexp2pd"),
                                           S_INIT("vexp2ps"),
                                           S_INIT("vexpandpd"),
                                           S_INIT("vexpandps"),
                                           S_INIT("vextractf128"),
                                           S_INIT("vextractf32x4"),
                                           S_INIT("vextractf64x4"),
                                           S_INIT("vextracti128"),
                                           S_INIT("vextracti32x4"),
                                           S_INIT("vextracti64x4"),
                                           S_INIT("vextractps"),
                                           S_INIT("vfixupimmpd"),
                                           S_INIT("vfixupimmps"),
                                           S_INIT("vfixupimmsd"),
                                           S_INIT("vfixupimmss"),
                                           S_INIT("vfmadd123pd"),
                                           S_INIT("vfmadd123ps"),
                                           S_INIT("vfmadd123sd"),
                                           S_INIT("vfmadd123ss"),
                                           S_INIT("vfmadd132pd"),
                                           S_INIT("vfmadd132ps"),
                                           S_INIT("vfmadd132sd"),
                                           S_INIT("vfmadd132ss"),
                                           S_INIT("vfmadd213pd"),
                                           S_INIT("vfmadd213ps"),
                                           S_INIT("vfmadd213sd"),
                                           S_INIT("vfmadd213ss"),
                                           S_INIT("vfmadd231pd"),
                                           S_INIT("vfmadd231ps"),
                                           S_INIT("vfmadd231sd"),
                                           S_INIT("vfmadd231ss"),
                                           S_INIT("vfmadd312pd"),
                                           S_INIT("vfmadd312ps"),
                                           S_INIT("vfmadd312sd"),
                                           S_INIT("vfmadd312ss"),
                                           S_INIT("vfmadd321pd"),
                                           S_INIT("vfmadd321ps"),
                                           S_INIT("vfmadd321sd"),
                                           S_INIT("vfmadd321ss"),
                                           S_INIT("vfmaddpd"),
                                           S_INIT("vfmaddps"),
                                           S_INIT("vfmaddsd"),
                                           S_INIT("vfmaddss"),
                                           S_INIT("vfmaddsub123pd"),
                                           S_INIT("vfmaddsub123ps"),
                                           S_INIT("vfmaddsub132pd"),
                                           S_INIT("vfmaddsub132ps"),
                                           S_INIT("vfmaddsub213pd"),
                                           S_INIT("vfmaddsub213ps"),
                                           S_INIT("vfmaddsub231pd"),
                                           S_INIT("vfmaddsub231ps"),
                                           S_INIT("vfmaddsub312pd"),
                                           S_INIT("vfmaddsub312ps"),
                                           S_INIT("vfmaddsub321pd"),
                                           S_INIT("vfmaddsub321ps"),
                                           S_INIT("vfmaddsubpd"),
                                           S_INIT("vfmaddsubps"),
                                           S_INIT("vfmsub123pd"),
                                           S_INIT("vfmsub123ps"),
                                           S_INIT("vfmsub123sd"),
                                           S_INIT("vfmsub123ss"),
                                           S_INIT("vfmsub132pd"),
                                           S_INIT("vfmsub132ps"),
                                           S_INIT("vfmsub132sd"),
                                           S_INIT("vfmsub132ss"),
                                           S_INIT("vfmsub213pd"),
                                           S_INIT("vfmsub213ps"),
                                           S_INIT("vfmsub213sd"),
                                           S_INIT("vfmsub213ss"),
                                           S_INIT("vfmsub231pd"),
                                           S_INIT("vfmsub231ps"),
                                           S_INIT("vfmsub231sd"),
                                           S_INIT("vfmsub231ss"),
                                           S_INIT("vfmsub312pd"),
                                           S_INIT("vfmsub312ps"),
                                           S_INIT("vfmsub312sd"),
                                           S_INIT("vfmsub312ss"),
                                           S_INIT("vfmsub321pd"),
                                           S_INIT("vfmsub321ps"),
                                           S_INIT("vfmsub321sd"),
                                           S_INIT("vfmsub321ss"),
                                           S_INIT("vfmsubadd123pd"),
                                           S_INIT("vfmsubadd123ps"),
                                           S_INIT("vfmsubadd132pd"),
                                           S_INIT("vfmsubadd132ps"),
                                           S_INIT("vfmsubadd213pd"),
                                           S_INIT("vfmsubadd213ps"),
                                           S_INIT("vfmsubadd231pd"),
                                           S_INIT("vfmsubadd231ps"),
                                           S_INIT("vfmsubadd312pd"),
                                           S_INIT("vfmsubadd312ps"),
                                           S_INIT("vfmsubadd321pd"),
                                           S_INIT("vfmsubadd321ps"),
                                           S_INIT("vfmsubaddpd"),
                                           S_INIT("vfmsubaddps"),
                                           S_INIT("vfmsubpd"),
                                           S_INIT("vfmsubps"),
                                           S_INIT("vfmsubsd"),
                                           S_INIT("vfmsubss"),
                                           S_INIT("vfnmadd123pd"),
                                           S_INIT("vfnmadd123ps"),
                                           S_INIT("vfnmadd123sd"),
                                           S_INIT("vfnmadd123ss"),
                                           S_INIT("vfnmadd132pd"),
                                           S_INIT("vfnmadd132ps"),
                                           S_INIT("vfnmadd132sd"),
                                           S_INIT("vfnmadd132ss"),
                                           S_INIT("vfnmadd213pd"),
                                           S_INIT("vfnmadd213ps"),
                                           S_INIT("vfnmadd213sd"),
                                           S_INIT("vfnmadd213ss"),
                                           S_INIT("vfnmadd231pd"),
                                           S_INIT("vfnmadd231ps"),
                                           S_INIT("vfnmadd231sd"),
                                           S_INIT("vfnmadd231ss"),
                                           S_INIT("vfnmadd312pd"),
                                           S_INIT("vfnmadd312ps"),
                                           S_INIT("vfnmadd312sd"),
                                           S_INIT("vfnmadd312ss"),
                                           S_INIT("vfnmadd321pd"),
                                           S_INIT("vfnmadd321ps"),
                                           S_INIT("vfnmadd321sd"),
                                           S_INIT("vfnmadd321ss"),
                                           S_INIT("vfnmaddpd"),
                                           S_INIT("vfnmaddps"),
                                           S_INIT("vfnmaddsd"),
                                           S_INIT("vfnmaddss"),
                                           S_INIT("vfnmsub123pd"),
                                           S_INIT("vfnmsub123ps"),
                                           S_INIT("vfnmsub123sd"),
                                           S_INIT("vfnmsub123ss"),
                                           S_INIT("vfnmsub132pd"),
                                           S_INIT("vfnmsub132ps"),
                                           S_INIT("vfnmsub132sd"),
                                           S_INIT("vfnmsub132ss"),
                                           S_INIT("vfnmsub213pd"),
                                           S_INIT("vfnmsub213ps"),
                                           S_INIT("vfnmsub213sd"),
                                           S_INIT("vfnmsub213ss"),
                                           S_INIT("vfnmsub231pd"),
                                           S_INIT("vfnmsub231ps"),
                                           S_INIT("vfnmsub231sd"),
                                           S_INIT("vfnmsub231ss"),
                                           S_INIT("vfnmsub312pd"),
                                           S_INIT("vfnmsub312ps"),
                                           S_INIT("vfnmsub312sd"),
                                           S_INIT("vfnmsub312ss"),
                                           S_INIT("vfnmsub321pd"),
                                           S_INIT("vfnmsub321ps"),
                                           S_INIT("vfnmsub321sd"),
                                           S_INIT("vfnmsub321ss"),
                                           S_INIT("vfnmsubpd"),
                                           S_INIT("vfnmsubps"),
                                           S_INIT("vfnmsubsd"),
                                           S_INIT("vfnmsubss"),
                                           S_INIT("vfrczpd"),
                                           S_INIT("vfrczps"),
                                           S_INIT("vfrczsd"),
                                           S_INIT("vfrczss"),
                                           S_INIT("vgatherdpd"),
                                           S_INIT("vgatherdps"),
                                           S_INIT("vgatherpf0dpd"),
                                           S_INIT("vgatherpf0dps"),
                                           S_INIT("vgatherpf0qpd"),
                                           S_INIT("vgatherpf0qps"),
                                           S_INIT("vgatherpf1dpd"),
                                           S_INIT("vgatherpf1dps"),
                                           S_INIT("vgatherpf1qpd"),
                                           S_INIT("vgatherpf1qps"),
                                           S_INIT("vgatherqpd"),
                                           S_INIT("vgatherqps"),
                                           S_INIT("vgetexppd"),
                                           S_INIT("vgetexpps"),
                                           S_INIT("vgetexpsd"),
                                           S_INIT("vgetexpss"),
                                           S_INIT("vgetmantpd"),
                                           S_INIT("vgetmantps"),
                                           S_INIT("vgetmantsd"),
                                           S_INIT("vgetmantss"),
                                           S_INIT("vhaddpd"),
                                           S_INIT("vhaddps"),
                                           S_INIT("vhsubpd"),
                                           S_INIT("vhsubps"),
                                           S_INIT("vinsertf128"),
                                           S_INIT("vinsertf32x4"),
                                           S_INIT("vinsertf64x4"),
                                           S_INIT("vinserti128"),
                                           S_INIT("vinserti32x4"),
                                           S_INIT("vinserti64x4"),
                                           S_INIT("vinsertps"),
                                           S_INIT("vlddqu"),
                                           S_INIT("vldmxcsr"),
                                           S_INIT("vldqqu"),
                                           S_INIT("vmaskmovdqu"),
                                           S_INIT("vmaskmovpd"),
                                           S_INIT("vmaskmovps"),
                                           S_INIT("vmaxpd"),
                                           S_INIT("vmaxps"),
                                           S_INIT("vmaxsd"),
                                           S_INIT("vmaxss"),
                                           S_INIT("vmcall"),
                                           S_INIT("vmclear"),
                                           S_INIT("vmfunc"),
                                           S_INIT("vminpd"),
                                           S_INIT("vminps"),
                                           S_INIT("vminsd"),
                                           S_INIT("vminss"),
                                           S_INIT("vmlaunch"),
                                           S_INIT("vmload"),
                                           S_INIT("vmmcall"),
                                           S_INIT("vmovapd"),
                                           S_INIT("vmovaps"),
                                           S_INIT("vmovd"),
                                           S_INIT("vmovddup"),
                                           S_INIT("vmovdqa"),
                                           S_INIT("vmovdqa32"),
                                           S_INIT("vmovdqa64"),
                                           S_INIT("vmovdqu"),
                                           S_INIT("vmovdqu32"),
                                           S_INIT("vmovdqu64"),
                                           S_INIT("vmovhlps"),
                                           S_INIT("vmovhpd"),
                                           S_INIT("vmovhps"),
                                           S_INIT("vmovlhps"),
                                           S_INIT("vmovlpd"),
                                           S_INIT("vmovlps"),
                                           S_INIT("vmovmskpd"),
                                           S_INIT("vmovmskps"),
                                           S_INIT("vmovntdq"),
                                           S_INIT("vmovntdqa"),
                                           S_INIT("vmovntpd"),
                                           S_INIT("vmovntps"),
                                           S_INIT("vmovntqq"),
                                           S_INIT("vmovq"),
                                           S_INIT("vmovqqa"),
                                           S_INIT("vmovqqu"),
                                           S_INIT("vmovsd"),
                                           S_INIT("vmovshdup"),
                                           S_INIT("vmovsldup"),
                                           S_INIT("vmovss"),
                                           S_INIT("vmovupd"),
                                           S_INIT("vmovups"),
                                           S_INIT("vmpsadbw"),
                                           S_INIT("vmptrld"),
                                           S_INIT("vmptrst"),
                                           S_INIT("vmread"),
                                           S_INIT("vmresume"),
                                           S_INIT("vmrun"),
                                           S_INIT("vmsave"),
                                           S_INIT("vmulpd"),
                                           S_INIT("vmulps"),
                                           S_INIT("vmulsd"),
                                           S_INIT("vmulss"),
                                           S_INIT("vmwrite"),
                                           S_INIT("vmxoff"),
                                           S_INIT("vmxon"),
                                           S_INIT("vorpd"),
                                           S_INIT("vorps"),
                                           S_INIT("vpabsb"),
                                           S_INIT("vpabsd"),
                                           S_INIT("vpabsq"),
                                           S_INIT("vpabsw"),
                                           S_INIT("vpackssdw"),
                                           S_INIT("vpacksswb"),
                                           S_INIT("vpackusdw"),
                                           S_INIT("vpackuswb"),
                                           S_INIT("vpaddb"),
                                           S_INIT("vpaddd"),
                                           S_INIT("vpaddq"),
                                           S_INIT("vpaddsb"),
                                           S_INIT("vpaddsw"),
                                           S_INIT("vpaddusb"),
                                           S_INIT("vpaddusw"),
                                           S_INIT("vpaddw"),
                                           S_INIT("vpalignr"),
                                           S_INIT("vpand"),
                                           S_INIT("vpandd"),
                                           S_INIT("vpandn"),
                                           S_INIT("vpandnd"),
                                           S_INIT("vpandnq"),
                                           S_INIT("vpandq"),
                                           S_INIT("vpavgb"),
                                           S_INIT("vpavgw"),
                                           S_INIT("vpblendd"),
                                           S_INIT("vpblendmd"),
                                           S_INIT("vpblendmq"),
                                           S_INIT("vpblendvb"),
                                           S_INIT("vpblendw"),
                                           S_INIT("vpbroadcastb"),
                                           S_INIT("vpbroadcastd"),
                                           S_INIT("vpbroadcastmb2q"),
                                           S_INIT("vpbroadcastmw2d"),
                                           S_INIT("vpbroadcastq"),
                                           S_INIT("vpbroadcastw"),
                                           S_INIT("vpclmulhqhqdq"),
                                           S_INIT("vpclmulhqlqdq"),
                                           S_INIT("vpclmullqhqdq"),
                                           S_INIT("vpclmullqlqdq"),
                                           S_INIT("vpclmulqdq"),
                                           S_INIT("vpcmov"),
                                           S_INIT("vpcmpd"),
                                           S_INIT("vpcmpeqb"),
                                           S_INIT("vpcmpeqd"),
                                           S_INIT("vpcmpeqq"),
                                           S_INIT("vpcmpequd"),
                                           S_INIT("vpcmpequq"),
                                           S_INIT("vpcmpeqw"),
                                           S_INIT("vpcmpestri"),
                                           S_INIT("vpcmpestrm"),
                                           S_INIT("vpcmpgtb"),
                                           S_INIT("vpcmpgtd"),
                                           S_INIT("vpcmpgtq"),
                                           S_INIT("vpcmpgtw"),
                                           S_INIT("vpcmpistri"),
                                           S_INIT("vpcmpistrm"),
                                           S_INIT("vpcmpled"),
                                           S_INIT("vpcmpleq"),
                                           S_INIT("vpcmpleud"),
                                           S_INIT("vpcmpleuq"),
                                           S_INIT("vpcmpltd"),
                                           S_INIT("vpcmpltq"),
                                           S_INIT("vpcmpltud"),
                                           S_INIT("vpcmpltuq"),
                                           S_INIT("vpcmpneqd"),
                                           S_INIT("vpcmpneqq"),
                                           S_INIT("vpcmpnequd"),
                                           S_INIT("vpcmpnequq"),
                                           S_INIT("vpcmpnled"),
                                           S_INIT("vpcmpnleq"),
                                           S_INIT("vpcmpnleud"),
                                           S_INIT("vpcmpnleuq"),
                                           S_INIT("vpcmpnltd"),
                                           S_INIT("vpcmpnltq"),
                                           S_INIT("vpcmpnltud"),
                                           S_INIT("vpcmpnltuq"),
                                           S_INIT("vpcmpq"),
                                           S_INIT("vpcmpud"),
                                           S_INIT("vpcmpuq"),
                                           S_INIT("vpcomb"),
                                           S_INIT("vpcomd"),
                                           S_INIT("vpcompressd"),
                                           S_INIT("vpcompressq"),
                                           S_INIT("vpcomq"),
                                           S_INIT("vpcomub"),
                                           S_INIT("vpcomud"),
                                           S_INIT("vpcomuq"),
                                           S_INIT("vpcomuw"),
                                           S_INIT("vpcomw"),
                                           S_INIT("vpconflictd"),
                                           S_INIT("vpconflictq"),
                                           S_INIT("vperm2f128"),
                                           S_INIT("vperm2i128"),
                                           S_INIT("vpermd"),
                                           S_INIT("vpermi2d"),
                                           S_INIT("vpermi2pd"),
                                           S_INIT("vpermi2ps"),
                                           S_INIT("vpermi2q"),
                                           S_INIT("vpermilpd"),
                                           S_INIT("vpermilps"),
                                           S_INIT("vpermpd"),
                                           S_INIT("vpermps"),
                                           S_INIT("vpermq"),
                                           S_INIT("vpermt2d"),
                                           S_INIT("vpermt2pd"),
                                           S_INIT("vpermt2ps"),
                                           S_INIT("vpermt2q"),
                                           S_INIT("vpexpandd"),
                                           S_INIT("vpexpandq"),
                                           S_INIT("vpextrb"),
                                           S_INIT("vpextrd"),
                                           S_INIT("vpextrq"),
                                           S_INIT("vpextrw"),
                                           S_INIT("vpgatherdd"),
                                           S_INIT("vpgatherdq"),
                                           S_INIT("vpgatherqd"),
                                           S_INIT("vpgatherqq"),
                                           S_INIT("vphaddbd"),
                                           S_INIT("vphaddbq"),
                                           S_INIT("vphaddbw"),
                                           S_INIT("vphaddd"),
                                           S_INIT("vphadddq"),
                                           S_INIT("vphaddsw"),
                                           S_INIT("vphaddubd"),
                                           S_INIT("vphaddubq"),
                                           S_INIT("vphaddubw"),
                                           S_INIT("vphaddudq"),
                                           S_INIT("vphadduwd"),
                                           S_INIT("vphadduwq"),
                                           S_INIT("vphaddw"),
                                           S_INIT("vphaddwd"),
                                           S_INIT("vphaddwq"),
                                           S_INIT("vphminposuw"),
                                           S_INIT("vphsubbw"),
                                           S_INIT("vphsubd"),
                                           S_INIT("vphsubdq"),
                                           S_INIT("vphsubsw"),
                                           S_INIT("vphsubw"),
                                           S_INIT("vphsubwd"),
                                           S_INIT("vpinsrb"),
                                           S_INIT("vpinsrd"),
                                           S_INIT("vpinsrq"),
                                           S_INIT("vpinsrw"),
                                           S_INIT("vplzcntd"),
                                           S_INIT("vplzcntq"),
                                           S_INIT("vpmacsdd"),
                                           S_INIT("vpmacsdqh"),
                                           S_INIT("vpmacsdql"),
                                           S_INIT("vpmacssdd"),
                                           S_INIT("vpmacssdqh"),
                                           S_INIT("vpmacssdql"),
                                           S_INIT("vpmacsswd"),
                                           S_INIT("vpmacssww"),
                                           S_INIT("vpmacswd"),
                                           S_INIT("vpmacsww"),
                                           S_INIT("vpmadcsswd"),
                                           S_INIT("vpmadcswd"),
                                           S_INIT("vpmaddubsw"),
                                           S_INIT("vpmaddwd"),
                                           S_INIT("vpmaskmovd"),
                                           S_INIT("vpmaskmovq"),
                                           S_INIT("vpmaxsb"),
                                           S_INIT("vpmaxsd"),
                                           S_INIT("vpmaxsq"),
                                           S_INIT("vpmaxsw"),
                                           S_INIT("vpmaxub"),
                                           S_INIT("vpmaxud"),
                                           S_INIT("vpmaxuq"),
                                           S_INIT("vpmaxuw"),
                                           S_INIT("vpminsb"),
                                           S_INIT("vpminsd"),
                                           S_INIT("vpminsq"),
                                           S_INIT("vpminsw"),
                                           S_INIT("vpminub"),
                                           S_INIT("vpminud"),
                                           S_INIT("vpminuq"),
                                           S_INIT("vpminuw"),
                                           S_INIT("vpmovdb"),
                                           S_INIT("vpmovdw"),
                                           S_INIT("vpmovmskb"),
                                           S_INIT("vpmovqb"),
                                           S_INIT("vpmovqd"),
                                           S_INIT("vpmovqw"),
                                           S_INIT("vpmovsdb"),
                                           S_INIT("vpmovsdw"),
                                           S_INIT("vpmovsqb"),
                                           S_INIT("vpmovsqd"),
                                           S_INIT("vpmovsqw"),
                                           S_INIT("vpmovsxbd"),
                                           S_INIT("vpmovsxbq"),
                                           S_INIT("vpmovsxbw"),
                                           S_INIT("vpmovsxdq"),
                                           S_INIT("vpmovsxwd"),
                                           S_INIT("vpmovsxwq"),
                                           S_INIT("vpmovusdb"),
                                           S_INIT("vpmovusdw"),
                                           S_INIT("vpmovusqb"),
                                           S_INIT("vpmovusqd"),
                                           S_INIT("vpmovusqw"),
                                           S_INIT("vpmovzxbd"),
                                           S_INIT("vpmovzxbq"),
                                           S_INIT("vpmovzxbw"),
                                           S_INIT("vpmovzxdq"),
                                           S_INIT("vpmovzxwd"),
                                           S_INIT("vpmovzxwq"),
                                           S_INIT("vpmuldq"),
                                           S_INIT("vpmulhrsw"),
                                           S_INIT("vpmulhuw"),
                                           S_INIT("vpmulhw"),
                                           S_INIT("vpmulld"),
                                           S_INIT("vpmullw"),
                                           S_INIT("vpmuludq"),
                                           S_INIT("vpor"),
                                           S_INIT("vpord"),
                                           S_INIT("vporq"),
                                           S_INIT("vpperm"),
                                           S_INIT("vprold"),
                                           S_INIT("vprolq"),
                                           S_INIT("vprolvd"),
                                           S_INIT("vprolvq"),
                                           S_INIT("vprord"),
                                           S_INIT("vprorq"),
                                           S_INIT("vprorvd"),
                                           S_INIT("vprorvq"),
                                           S_INIT("vprotb"),
                                           S_INIT("vprotd"),
                                           S_INIT("vprotq"),
                                           S_INIT("vprotw"),
                                           S_INIT("vpsadbw"),
                                           S_INIT("vpscatterdd"),
                                           S_INIT("vpscatterdq"),
                                           S_INIT("vpscatterqd"),
                                           S_INIT("vpscatterqq"),
                                           S_INIT("vpshab"),
                                           S_INIT("vpshad"),
                                           S_INIT("vpshaq"),
                                           S_INIT("vpshaw"),
                                           S_INIT("vpshlb"),
                                           S_INIT("vpshld"),
                                           S_INIT("vpshlq"),
                                           S_INIT("vpshlw"),
                                           S_INIT("vpshufb"),
                                           S_INIT("vpshufd"),
                                           S_INIT("vpshufhw"),
                                           S_INIT("vpshuflw"),
                                           S_INIT("vpsignb"),
                                           S_INIT("vpsignd"),
                                           S_INIT("vpsignw"),
                                           S_INIT("vpslld"),
                                           S_INIT("vpslldq"),
                                           S_INIT("vpsllq"),
                                           S_INIT("vpsllvd"),
                                           S_INIT("vpsllvq"),
                                           S_INIT("vpsllw"),
                                           S_INIT("vpsrad"),
                                           S_INIT("vpsraq"),
                                           S_INIT("vpsravd"),
                                           S_INIT("vpsravq"),
                                           S_INIT("vpsraw"),
                                           S_INIT("vpsrld"),
                                           S_INIT("vpsrldq"),
                                           S_INIT("vpsrlq"),
                                           S_INIT("vpsrlvd"),
                                           S_INIT("vpsrlvq"),
                                           S_INIT("vpsrlw"),
                                           S_INIT("vpsubb"),
                                           S_INIT("vpsubd"),
                                           S_INIT("vpsubq"),
                                           S_INIT("vpsubsb"),
                                           S_INIT("vpsubsw"),
                                           S_INIT("vpsubusb"),
                                           S_INIT("vpsubusw"),
                                           S_INIT("vpsubw"),
                                           S_INIT("vpternlogd"),
                                           S_INIT("vpternlogq"),
                                           S_INIT("vptest"),
                                           S_INIT("vptestmd"),
                                           S_INIT("vptestmq"),
                                           S_INIT("vptestnmd"),
                                           S_INIT("vptestnmq"),
                                           S_INIT("vpunpckhbw"),
                                           S_INIT("vpunpckhdq"),
                                           S_INIT("vpunpckhqdq"),
                                           S_INIT("vpunpckhwd"),
                                           S_INIT("vpunpcklbw"),
                                           S_INIT("vpunpckldq"),
                                           S_INIT("vpunpcklqdq"),
                                           S_INIT("vpunpcklwd"),
                                           S_INIT("vpxor"),
                                           S_INIT("vpxord"),
                                           S_INIT("vpxorq"),
                                           S_INIT("vrcp14pd"),
                                           S_INIT("vrcp14ps"),
                                           S_INIT("vrcp14sd"),
                                           S_INIT("vrcp14ss"),
                                           S_INIT("vrcp28pd"),
                                           S_INIT("vrcp28ps"),
                                           S_INIT("vrcp28sd"),
                                           S_INIT("vrcp28ss"),
                                           S_INIT("vrcpps"),
                                           S_INIT("vrcpss"),
                                           S_INIT("vrndscalepd"),
                                           S_INIT("vrndscaleps"),
                                           S_INIT("vrndscalesd"),
                                           S_INIT("vrndscaless"),
                                           S_INIT("vroundpd"),
                                           S_INIT("vroundps"),
                                           S_INIT("vroundsd"),
                                           S_INIT("vroundss"),
                                           S_INIT("vrsqrt14pd"),
                                           S_INIT("vrsqrt14ps"),
                                           S_INIT("vrsqrt14sd"),
                                           S_INIT("vrsqrt14ss"),
                                           S_INIT("vrsqrt28pd"),
                                           S_INIT("vrsqrt28ps"),
                                           S_INIT("vrsqrt28sd"),
                                           S_INIT("vrsqrt28ss"),
                                           S_INIT("vrsqrtps"),
                                           S_INIT("vrsqrtss"),
                                           S_INIT("vscalefpd"),
                                           S_INIT("vscalefps"),
                                           S_INIT("vscalefsd"),
                                           S_INIT("vscalefss"),
                                           S_INIT("vscatterdpd"),
                                           S_INIT("vscatterdps"),
                                           S_INIT("vscatterpf0dpd"),
                                           S_INIT("vscatterpf0dps"),
                                           S_INIT("vscatterpf0qpd"),
                                           S_INIT("vscatterpf0qps"),
                                           S_INIT("vscatterpf1dpd"),
                                           S_INIT("vscatterpf1dps"),
                                           S_INIT("vscatterpf1qpd"),
                                           S_INIT("vscatterpf1qps"),
                                           S_INIT("vscatterqpd"),
                                           S_INIT("vscatterqps"),
                                           S_INIT("vshuff32x4"),
                                           S_INIT("vshuff64x2"),
                                           S_INIT("vshufi32x4"),
                                           S_INIT("vshufi64x2"),
                                           S_INIT("vshufpd"),
                                           S_INIT("vshufps"),
                                           S_INIT("vsqrtpd"),
                                           S_INIT("vsqrtps"),
                                           S_INIT("vsqrtsd"),
                                           S_INIT("vsqrtss"),
                                           S_INIT("vstmxcsr"),
                                           S_INIT("vsubpd"),
                                           S_INIT("vsubps"),
                                           S_INIT("vsubsd"),
                                           S_INIT("vsubss"),
                                           S_INIT("vtestpd"),
                                           S_INIT("vtestps"),
                                           S_INIT("vucomisd"),
                                           S_INIT("vucomiss"),
                                           S_INIT("vunpckhpd"),
                                           S_INIT("vunpckhps"),
                                           S_INIT("vunpcklpd"),
                                           S_INIT("vunpcklps"),
                                           S_INIT("vxorpd"),
                                           S_INIT("vxorps"),
                                           S_INIT("vzeroall"),
                                           S_INIT("vzeroupper"),
                                           S_INIT("wbinvd"),
                                           S_INIT("wrfsbase"),
                                           S_INIT("wrgsbase"),
                                           S_INIT("wrmsr"),
                                           S_INIT("wrshr"),
                                           S_INIT("xabort"),
                                           S_INIT("xadd"),
                                           S_INIT("xaquire"),
                                           S_INIT("xbegin"),
                                           S_INIT("xbts"),
                                           S_INIT("xchg"),
                                           S_INIT("xcryptcbc"),
                                           S_INIT("xcryptcfb"),
                                           S_INIT("xcryptctr"),
                                           S_INIT("xcryptecb"),
                                           S_INIT("xcryptofb"),
                                           S_INIT("xend"),
                                           S_INIT("xgetbv"),
                                           S_INIT("xlat"),
                                           S_INIT("xlatb"),
                                           S_INIT("xor"),
                                           S_INIT("xorpd"),
                                           S_INIT("xorps"),
                                           S_INIT("xrelease"),
                                           S_INIT("xrstor"),
                                           S_INIT("xrstor64"),
                                           S_INIT("xsave"),
                                           S_INIT("xsave64"),
                                           S_INIT("xsaveopt"),
                                           S_INIT("xsaveopt64"),
                                           S_INIT("xsetbv"),
                                           S_INIT("xsha1"),
                                           S_INIT("xsha256"),
                                           S_INIT("xstore"),
                                           S_INIT("xtest")};
static const Bytes HL_X86ASM_TYPES[] = {
    S_INIT("a32"),   S_INIT("abs"),     S_INIT("ah"),     S_INIT("al"),
    S_INIT("ax"),    S_INIT("bh"),      S_INIT("bl"),     S_INIT("bnd0"),
    S_INIT("bnd1"),  S_INIT("bnd2"),    S_INIT("bnd3"),   S_INIT("bp"),
    S_INIT("bpl"),   S_INIT("bx"),      S_INIT("byte"),   S_INIT("ch"),
    S_INIT("cl"),    S_INIT("cr0"),     S_INIT("cr1"),    S_INIT("cr2"),
    S_INIT("cr3"),   S_INIT("cr4"),     S_INIT("cr8"),    S_INIT("cs"),
    S_INIT("cx"),    S_INIT("ddq"),     S_INIT("dh"),     S_INIT("di"),
    S_INIT("dil"),   S_INIT("dl"),      S_INIT("do"),     S_INIT("dr0"),
    S_INIT("dr1"),   S_INIT("dr2"),     S_INIT("dr3"),    S_INIT("dr8"),
    S_INIT("ds"),    S_INIT("dt"),      S_INIT("dword"),  S_INIT("dx"),
    S_INIT("dy"),    S_INIT("dz"),      S_INIT("eax"),    S_INIT("ebp"),
    S_INIT("ebx"),   S_INIT("ecx"),     S_INIT("edi"),    S_INIT("edx"),
    S_INIT("eip"),   S_INIT("es"),      S_INIT("esi"),    S_INIT("esp"),
    S_INIT("far"),   S_INIT("fs"),      S_INIT("gs"),     S_INIT("ip"),
    S_INIT("k0"),    S_INIT("k1"),      S_INIT("k2"),     S_INIT("k3"),
    S_INIT("k4"),    S_INIT("k5"),      S_INIT("k6"),     S_INIT("k7"),
    S_INIT("mm0"),   S_INIT("mm1"),     S_INIT("mm2"),    S_INIT("mm3"),
    S_INIT("mm4"),   S_INIT("mm5"),     S_INIT("mm6"),    S_INIT("mm7"),
    S_INIT("near"),  S_INIT("nosplit"), S_INIT("ptr"),    S_INIT("qword"),
    S_INIT("r0"),    S_INIT("r0b"),     S_INIT("r0d"),    S_INIT("r0h"),
    S_INIT("r0l"),   S_INIT("r0w"),     S_INIT("r1"),     S_INIT("r10"),
    S_INIT("r10b"),  S_INIT("r10d"),    S_INIT("r10l"),   S_INIT("r10w"),
    S_INIT("r11"),   S_INIT("r11b"),    S_INIT("r11d"),   S_INIT("r11l"),
    S_INIT("r11w"),  S_INIT("r12"),     S_INIT("r12b"),   S_INIT("r12d"),
    S_INIT("r12l"),  S_INIT("r12w"),    S_INIT("r13"),    S_INIT("r13b"),
    S_INIT("r13d"),  S_INIT("r13l"),    S_INIT("r13w"),   S_INIT("r14"),
    S_INIT("r14b"),  S_INIT("r14d"),    S_INIT("r14l"),   S_INIT("r14w"),
    S_INIT("r15"),   S_INIT("r15b"),    S_INIT("r15d"),   S_INIT("r15l"),
    S_INIT("r15w"),  S_INIT("r1b"),     S_INIT("r1d"),    S_INIT("r1h"),
    S_INIT("r1l"),   S_INIT("r1w"),     S_INIT("r2"),     S_INIT("r2b"),
    S_INIT("r2d"),   S_INIT("r2h"),     S_INIT("r2l"),    S_INIT("r2w"),
    S_INIT("r3"),    S_INIT("r3b"),     S_INIT("r3d"),    S_INIT("r3h"),
    S_INIT("r3l"),   S_INIT("r3w"),     S_INIT("r4"),     S_INIT("r4b"),
    S_INIT("r4d"),   S_INIT("r4l"),     S_INIT("r4w"),    S_INIT("r5"),
    S_INIT("r5b"),   S_INIT("r5d"),     S_INIT("r5l"),    S_INIT("r5w"),
    S_INIT("r6"),    S_INIT("r6b"),     S_INIT("r6d"),    S_INIT("r6l"),
    S_INIT("r6w"),   S_INIT("r7"),      S_INIT("r7b"),    S_INIT("r7d"),
    S_INIT("r7l"),   S_INIT("r7w"),     S_INIT("r8"),     S_INIT("r8b"),
    S_INIT("r8d"),   S_INIT("r8l"),     S_INIT("r8w"),    S_INIT("r9"),
    S_INIT("r9b"),   S_INIT("r9d"),     S_INIT("r9l"),    S_INIT("r9w"),
    S_INIT("rax"),   S_INIT("rbp"),     S_INIT("rbx"),    S_INIT("rcx"),
    S_INIT("rdi"),   S_INIT("rdx"),     S_INIT("rel"),    S_INIT("resdq"),
    S_INIT("reso"),  S_INIT("rest"),    S_INIT("resy"),   S_INIT("resz"),
    S_INIT("rip"),   S_INIT("rsi"),     S_INIT("rsp"),    S_INIT("seg"),
    S_INIT("si"),    S_INIT("sil"),     S_INIT("sp"),     S_INIT("spl"),
    S_INIT("ss"),    S_INIT("st"),      S_INIT("st0"),    S_INIT("st1"),
    S_INIT("st2"),   S_INIT("st3"),     S_INIT("st4"),    S_INIT("st5"),
    S_INIT("st6"),   S_INIT("st7"),     S_INIT("strict"), S_INIT("tr3"),
    S_INIT("tr4"),   S_INIT("tr5"),     S_INIT("tr6"),    S_INIT("tr7"),
    S_INIT("word"),  S_INIT("wrt"),     S_INIT("xmm0"),   S_INIT("xmm1"),
    S_INIT("xmm10"), S_INIT("xmm11"),   S_INIT("xmm12"),  S_INIT("xmm13"),
    S_INIT("xmm14"), S_INIT("xmm15"),   S_INIT("xmm16"),  S_INIT("xmm17"),
    S_INIT("xmm18"), S_INIT("xmm19"),   S_INIT("xmm2"),   S_INIT("xmm20"),
    S_INIT("xmm21"), S_INIT("xmm22"),   S_INIT("xmm23"),  S_INIT("xmm24"),
    S_INIT("xmm25"), S_INIT("xmm26"),   S_INIT("xmm27"),  S_INIT("xmm28"),
    S_INIT("xmm29"), S_INIT("xmm3"),    S_INIT("xmm30"),  S_INIT("xmm31"),
    S_INIT("xmm4"),  S_INIT("xmm5"),    S_INIT("xmm6"),   S_INIT("xmm7"),
    S_INIT("xmm8"),  S_INIT("xmm9"),    S_INIT("ymm0"),   S_INIT("ymm1"),
    S_INIT("ymm10"), S_INIT("ymm11"),   S_INIT("ymm12"),  S_INIT("ymm13"),
    S_INIT("ymm14"), S_INIT("ymm15"),   S_INIT("ymm16"),  S_INIT("ymm17"),
    S_INIT("ymm18"), S_INIT("ymm19"),   S_INIT("ymm2"),   S_INIT("ymm20"),
    S_INIT("ymm21"), S_INIT("ymm22"),   S_INIT("ymm23"),  S_INIT("ymm24"),
    S_INIT("ymm25"), S_INIT("ymm26"),   S_INIT("ymm27"),  S_INIT("ymm28"),
    S_INIT("ymm29"), S_INIT("ymm3"),    S_INIT("ymm30"),  S_INIT("ymm31"),
    S_INIT("ymm4"),  S_INIT("ymm5"),    S_INIT("ymm6"),   S_INIT("ymm7"),
    S_INIT("ymm8"),  S_INIT("ymm9"),    S_INIT("zmm0"),   S_INIT("zmm1"),
    S_INIT("zmm10"), S_INIT("zmm11"),   S_INIT("zmm12"),  S_INIT("zmm13"),
    S_INIT("zmm14"), S_INIT("zmm15"),   S_INIT("zmm16"),  S_INIT("zmm17"),
    S_INIT("zmm18"), S_INIT("zmm19"),   S_INIT("zmm2"),   S_INIT("zmm20"),
    S_INIT("zmm21"), S_INIT("zmm22"),   S_INIT("zmm23"),  S_INIT("zmm24"),
    S_INIT("zmm25"), S_INIT("zmm26"),   S_INIT("zmm27"),  S_INIT("zmm28"),
    S_INIT("zmm29"), S_INIT("zmm3"),    S_INIT("zmm30"),  S_INIT("zmm31"),
    S_INIT("zmm4"),  S_INIT("zmm5"),    S_INIT("zmm6"),   S_INIT("zmm7"),
    S_INIT("zmm8"),  S_INIT("zmm9")};
static const Bytes HL_YAML_LITERALS[] = {S_INIT("false"), S_INIT("no"),
                                         S_INIT("null"), S_INIT("true"),
                                         S_INIT("yes")};
static const Bytes HL_SH_KEYWORDS[] = {
    S_INIT("case"), S_INIT("coproc"), S_INIT("do"),       S_INIT("done"),
    S_INIT("elif"), S_INIT("else"),   S_INIT("esac"),     S_INIT("export"),
    S_INIT("fi"),   S_INIT("for"),    S_INIT("function"), S_INIT("if"),
    S_INIT("in"),   S_INIT("local"),  S_INIT("return"),   S_INIT("select"),
    S_INIT("then"), S_INIT("time"),   S_INIT("until"),    S_INIT("while")};
static const Bytes HL_SH_TYPES[] = {
    S_INIT("alias"),        S_INIT("arch"),
    S_INIT("autoload"),     S_INIT("b2sum"),
    S_INIT("base32"),       S_INIT("base64"),
    S_INIT("basename"),     S_INIT("bg"),
    S_INIT("bind"),         S_INIT("bindkey"),
    S_INIT("break"),        S_INIT("builtin"),
    S_INIT("bye"),          S_INIT("caller"),
    S_INIT("cap"),          S_INIT("cat"),
    S_INIT("cd"),           S_INIT("chcon"),
    S_INIT("chdir"),        S_INIT("chgrp"),
    S_INIT("chmod"),        S_INIT("chown"),
    S_INIT("chroot"),       S_INIT("cksum"),
    S_INIT("clone"),        S_INIT("comm"),
    S_INIT("command"),      S_INIT("comparguments"),
    S_INIT("compcall"),     S_INIT("compctl"),
    S_INIT("compdescribe"), S_INIT("compfiles"),
    S_INIT("compgroups"),   S_INIT("compquote"),
    S_INIT("comptags"),     S_INIT("comptry"),
    S_INIT("compvalues"),   S_INIT("continue"),
    S_INIT("cp"),           S_INIT("csplit"),
    S_INIT("cut"),          S_INIT("date"),
    S_INIT("dd"),           S_INIT("declare"),
    S_INIT("df"),           S_INIT("dir"),
    S_INIT("dircolors"),    S_INIT("dirname"),
    S_INIT("dirs"),         S_INIT("disable"),
    S_INIT("disown"),       S_INIT("du"),
    S_INIT("echo"),         S_INIT("echotc"),
    S_INIT("echoti"),       S_INIT("emulate"),
    S_INIT("enable"),       S_INIT("env"),
    S_INIT("eval"),         S_INIT("exec"),
    S_INIT("exit"),         S_INIT("expand"),
    S_INIT("expr"),         S_INIT("factor"),
    S_INIT("fc"),           S_INIT("fg"),
    S_INIT("float"),        S_INIT("fmt"),
    S_INIT("fold"),         S_INIT("functions"),
    S_INIT("getcap"),       S_INIT("getln"),
    S_INIT("getopts"),      S_INIT("groups"),
    S_INIT("hash"),         S_INIT("head"),
    S_INIT("help"),         S_INIT("history"),
    S_INIT("hostid"),       S_INIT("id"),
    S_INIT("integer"),      S_INIT("jobs"),
    S_INIT("join"),         S_INIT("kill"),
    S_INIT("let"),          S_INIT("limit"),
    S_INIT("link"),         S_INIT("ln"),
    S_INIT("log"),          S_INIT("logname"),
    S_INIT("logout"),       S_INIT("ls"),
    S_INIT("mapfile"),      S_INIT("md5sum"),
    S_INIT("mkdir"),        S_INIT("mkfifo"),
    S_INIT("mknod"),        S_INIT("mktemp"),
    S_INIT("mv"),           S_INIT("nice"),
    S_INIT("nl"),           S_INIT("noglob"),
    S_INIT("nohup"),        S_INIT("nproc"),
    S_INIT("numfmt"),       S_INIT("od"),
    S_INIT("paste"),        S_INIT("pathchk"),
    S_INIT("pinky"),        S_INIT("popd"),
    S_INIT("pr"),           S_INIT("print"),
    S_INIT("printenv"),     S_INIT("printf"),
    S_INIT("ptx"),          S_INIT("pushd"),
    S_INIT("pushln"),       S_INIT("pwd"),
    S_INIT("read"),         S_INIT("readarray"),
    S_INIT("readlink"),     S_INIT("readonly"),
    S_INIT("realpath"),     S_INIT("rehash"),
    S_INIT("rm"),           S_INIT("rmdir"),
    S_INIT("runcon"),       S_INIT("sched"),
    S_INIT("seq"),          S_INIT("set"),
    S_INIT("setcap"),       S_INIT("setopt"),
    S_INIT("sha1sum"),      S_INIT("sha224sum"),
    S_INIT("sha256sum"),    S_INIT("sha384sum"),
    S_INIT("sha512sum"),    S_INIT("shift"),
    S_INIT("shopt"),        S_INIT("shred"),
    S_INIT("shuf"),         S_INIT("sleep"),
    S_INIT("sort"),         S_INIT("source"),
    S_INIT("split"),        S_INIT("stat"),
    S_INIT("stdbuf"),       S_INIT("stty"),
    S_INIT("sudo"),         S_INIT("sum"),
    S_INIT("suspend"),      S_INIT("sync"),
    S_INIT("tac"),          S_INIT("tail"),
    S_INIT("tee"),          S_INIT("test"),
    S_INIT("timeout"),      S_INIT("times"),
    S_INIT("touch"),        S_INIT("tr"),
    S_INIT("trap"),         S_INIT("truncate"),
    S_INIT("tsort"),        S_INIT("tty"),
    S_INIT("ttyctl"),       S_INIT("type"),
    S_INIT("typeset"),      S_INIT("ulimit"),
    S_INIT("umask"),        S_INIT("unalias"),
    S_INIT("uname"),        S_INIT("unexpand"),
    S_INIT("unfunction"),   S_INIT("unhash"),
    S_INIT("uniq"),         S_INIT("unlimit"),
    S_INIT("unlink"),       S_INIT("unset"),
    S_INIT("unsetopt"),     S_INIT("uptime"),
    S_INIT("users"),        S_INIT("vared"),
    S_INIT("vdir"),         S_INIT("wait"),
    S_INIT("wc"),           S_INIT("whence"),
    S_INIT("where"),        S_INIT("which"),
    S_INIT("who"),          S_INIT("whoami"),
    S_INIT("yes"),          S_INIT("zcompile"),
    S_INIT("zformat"),      S_INIT("zftp"),
    S_INIT("zle"),          S_INIT("zmodload"),
    S_INIT("zparseopts"),   S_INIT("zprof"),
    S_INIT("zpty"),         S_INIT("zregexparse"),
    S_INIT("zsocket"),      S_INIT("zstyle"),
    S_INIT("ztcp")};
static const Bytes HL_SH_LITERALS[] = {S_INIT("false"), S_INIT("true")};

// Sorted by name: `hl_lang_find` searches it.
static const HlLang HL_LANGS[] = {
    {.name = S_INIT("awk"),
     .family = HlFamilyCode,
     .flags = 0,
     .line_comments = {S_INIT("#")},
     .quotes = S_INIT("\""),
     .keywords = HL_AWK_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_AWK_KEYWORDS),
     .types = HL_AWK_TYPES,
     .types_len = ARRAY_LEN(HL_AWK_TYPES)},
    {.name = S_INIT("c"),
     .family = HlFamilyCode,
     .flags = HlFlagHashLineMeta,
     .line_comments = {S_INIT("//")},
     .block_open = S_INIT("/*"),
     .block_close = S_INIT("*/"),
     .quotes = S_INIT("\"'"),
     .keywords = HL_C_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_C_KEYWORDS),
     .types = HL_C_TYPES,
     .types_len = ARRAY_LEN(HL_C_TYPES),
     .literals = HL_C_LITERALS,
     .literals_len = ARRAY_LEN(HL_C_LITERALS)},
    {.name = S_INIT("cmake"),
     .family = HlFamilyCode,
     .flags = HlFlagCaseInsensitive,
     .line_comments = {S_INIT("#")},
     .quotes = S_INIT("\""),
     .ident_extra = S_INIT("-"),
     .keywords = HL_CMAKE_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_CMAKE_KEYWORDS)},
    {.name = S_INIT("cpp"),
     .family = HlFamilyCode,
     .flags = HlFlagHashLineMeta,
     .line_comments = {S_INIT("//")},
     .block_open = S_INIT("/*"),
     .block_close = S_INIT("*/"),
     .quotes = S_INIT("\"'"),
     .keywords = HL_CPP_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_CPP_KEYWORDS),
     .types = HL_CPP_TYPES,
     .types_len = ARRAY_LEN(HL_CPP_TYPES),
     .literals = HL_CPP_LITERALS,
     .literals_len = ARRAY_LEN(HL_CPP_LITERALS)},
    {.name = S_INIT("css"),
     .family = HlFamilyCode,
     .flags = 0,
     .block_open = S_INIT("/*"),
     .block_close = S_INIT("*/"),
     .quotes = S_INIT("\"'"),
     .ident_extra = S_INIT("-"),
     .keywords = HL_CSS_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_CSS_KEYWORDS)},
    {.name = S_INIT("diff"), .family = HlFamilyDiff, .flags = 0},
    {.name = S_INIT("dockerfile"),
     .family = HlFamilyCode,
     .flags = HlFlagCaseInsensitive,
     .line_comments = {S_INIT("#")},
     .quotes = S_INIT("\"'"),
     .keywords = HL_DOCKERFILE_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_DOCKERFILE_KEYWORDS)},
    {.name = S_INIT("dtrace"),
     .family = HlFamilyCode,
     .flags = HlFlagHashLineMeta,
     .line_comments = {S_INIT("//")},
     .block_open = S_INIT("/*"),
     .block_close = S_INIT("*/"),
     .quotes = S_INIT("\""),
     .ident_extra = S_INIT("$"),
     .keywords = HL_DTRACE_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_DTRACE_KEYWORDS),
     .types = HL_DTRACE_TYPES,
     .types_len = ARRAY_LEN(HL_DTRACE_TYPES)},
    {.name = S_INIT("gnuplot"),
     .family = HlFamilyCode,
     .flags = 0,
     .line_comments = {S_INIT("#")},
     .quotes = S_INIT("\"'"),
     .keywords = HL_GNUPLOT_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_GNUPLOT_KEYWORDS)},
    {.name = S_INIT("go"),
     .family = HlFamilyCode,
     .flags = 0,
     .line_comments = {S_INIT("//")},
     .block_open = S_INIT("/*"),
     .block_close = S_INIT("*/"),
     .quotes = S_INIT("\"'`"),
     .keywords = HL_GO_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_GO_KEYWORDS),
     .types = HL_GO_TYPES,
     .types_len = ARRAY_LEN(HL_GO_TYPES),
     .literals = HL_GO_LITERALS,
     .literals_len = ARRAY_LEN(HL_GO_LITERALS)},
    {.name = S_INIT("html"),
     .family = HlFamilyCode,
     .flags = 0,
     .block_open = S_INIT("<!--"),
     .block_close = S_INIT("-->"),
     .quotes = S_INIT("\"'"),
     .ident_extra = S_INIT("-")},
    {.name = S_INIT("javascript"),
     .family = HlFamilyCode,
     .flags = 0,
     .line_comments = {S_INIT("//")},
     .block_open = S_INIT("/*"),
     .block_close = S_INIT("*/"),
     .quotes = S_INIT("\"'`"),
     .keywords = HL_JAVASCRIPT_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_JAVASCRIPT_KEYWORDS),
     .types = HL_JAVASCRIPT_TYPES,
     .types_len = ARRAY_LEN(HL_JAVASCRIPT_TYPES),
     .literals = HL_JAVASCRIPT_LITERALS,
     .literals_len = ARRAY_LEN(HL_JAVASCRIPT_LITERALS)},
    {.name = S_INIT("json"),
     .family = HlFamilyCode,
     .flags = 0,
     .quotes = S_INIT("\""),
     .literals = HL_JSON_LITERALS,
     .literals_len = ARRAY_LEN(HL_JSON_LITERALS)},
    {.name = S_INIT("kotlin"),
     .family = HlFamilyCode,
     .flags = 0,
     .line_comments = {S_INIT("//")},
     .block_open = S_INIT("/*"),
     .block_close = S_INIT("*/"),
     .quotes = S_INIT("\"'"),
     .keywords = HL_KOTLIN_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_KOTLIN_KEYWORDS),
     .types = HL_KOTLIN_TYPES,
     .types_len = ARRAY_LEN(HL_KOTLIN_TYPES),
     .literals = HL_KOTLIN_LITERALS,
     .literals_len = ARRAY_LEN(HL_KOTLIN_LITERALS)},
    {.name = S_INIT("lua"),
     .family = HlFamilyCode,
     .flags = 0,
     .line_comments = {S_INIT("--")},
     .block_open = S_INIT("--[["),
     .block_close = S_INIT("]]"),
     .long_string_open = S_INIT("[["),
     .long_string_close = S_INIT("]]"),
     .quotes = S_INIT("\"'"),
     .keywords = HL_LUA_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_LUA_KEYWORDS),
     .types = HL_LUA_TYPES,
     .types_len = ARRAY_LEN(HL_LUA_TYPES),
     .literals = HL_LUA_LITERALS,
     .literals_len = ARRAY_LEN(HL_LUA_LITERALS)},
    {.name = S_INIT("makefile"),
     .family = HlFamilyCode,
     .flags = HlFlagLabelMeta,
     .line_comments = {S_INIT("#")},
     .quotes = S_INIT("\"'"),
     .ident_extra = S_INIT("-."),
     .keywords = HL_MAKEFILE_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_MAKEFILE_KEYWORDS)},
    {.name = S_INIT("markdown"), .family = HlFamilyPlain, .flags = 0},
    {.name = S_INIT("odin"),
     .family = HlFamilyCode,
     .flags = HlFlagNestedComments,
     .line_comments = {S_INIT("//")},
     .block_open = S_INIT("/*"),
     .block_close = S_INIT("*/"),
     .quotes = S_INIT("\"'`"),
     .meta_prefix = '#',
     .keywords = HL_ODIN_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_ODIN_KEYWORDS),
     .types = HL_ODIN_TYPES,
     .types_len = ARRAY_LEN(HL_ODIN_TYPES),
     .literals = HL_ODIN_LITERALS,
     .literals_len = ARRAY_LEN(HL_ODIN_LITERALS)},
    {.name = S_INIT("plaintext"), .family = HlFamilyPlain, .flags = 0},
    {.name = S_INIT("rust"),
     .family = HlFamilyCode,
     .flags = HlFlagNestedComments | HlFlagRustStrings | HlFlagUpperIsType,
     .line_comments = {S_INIT("//")},
     .block_open = S_INIT("/*"),
     .block_close = S_INIT("*/"),
     .quotes = S_INIT("\""),
     .meta_prefix = '#',
     .keywords = HL_RUST_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_RUST_KEYWORDS),
     .types = HL_RUST_TYPES,
     .types_len = ARRAY_LEN(HL_RUST_TYPES),
     .literals = HL_RUST_LITERALS,
     .literals_len = ARRAY_LEN(HL_RUST_LITERALS)},
    {.name = S_INIT("scheme"),
     .family = HlFamilyCode,
     .flags = HlFlagNestedComments | HlFlagCallAfterParen,
     .line_comments = {S_INIT(";")},
     .block_open = S_INIT("#|"),
     .block_close = S_INIT("|#"),
     .quotes = S_INIT("\""),
     .ident_extra = S_INIT("-!?*<>=/+.:#"),
     .keywords = HL_SCHEME_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_SCHEME_KEYWORDS),
     .types = HL_SCHEME_TYPES,
     .types_len = ARRAY_LEN(HL_SCHEME_TYPES),
     .literals = HL_SCHEME_LITERALS,
     .literals_len = ARRAY_LEN(HL_SCHEME_LITERALS)},
    {.name = S_INIT("shell"), .family = HlFamilyShell, .flags = 0},
    {.name = S_INIT("sql"),
     .family = HlFamilyCode,
     .flags = HlFlagCaseInsensitive,
     .line_comments = {S_INIT("--")},
     .block_open = S_INIT("/*"),
     .block_close = S_INIT("*/"),
     .quotes = S_INIT("'"),
     .keywords = HL_SQL_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_SQL_KEYWORDS),
     .types = HL_SQL_TYPES,
     .types_len = ARRAY_LEN(HL_SQL_TYPES)},
    {.name = S_INIT("toml"),
     .family = HlFamilyCode,
     .flags = HlFlagLabelMeta,
     .line_comments = {S_INIT("#")},
     .quotes = S_INIT("\"'"),
     .ident_extra = S_INIT("-"),
     .literals = HL_TOML_LITERALS,
     .literals_len = ARRAY_LEN(HL_TOML_LITERALS)},
    {.name = S_INIT("x86asm"),
     .family = HlFamilyCode,
     .flags = HlFlagCaseInsensitive | HlFlagLabelMeta,
     .line_comments = {S_INIT(";")},
     .quotes = S_INIT("\"'"),
     .ident_extra = S_INIT("."),
     .meta_prefix = '%',
     .keywords = HL_X86ASM_KEYWORDS,
     .keywords_len = ARRAY_LEN(HL_X86ASM_KEYWORDS),
     .types = HL_X86ASM_TYPES,
     .types_len = ARRAY_LEN(HL_X86ASM_TYPES)},
    {.name = S_INIT("yaml"),
     .family = HlFamilyCode,
     .flags = HlFlagLabelMeta,
     .line_comments = {S_INIT("#")},
     .quotes = S_INIT("\"'"),
     .ident_extra = S_INIT("-"),
     .literals = HL_YAML_LITERALS,
     .literals_len = ARRAY_LEN(HL_YAML_LITERALS)},
};

static const HlLang HL_LANG_SH = {.name = S_INIT("sh"),
                                  .family = HlFamilyCode,
                                  .flags = 0,
                                  .line_comments = {S_INIT("#")},
                                  .quotes = S_INIT("\"'"),
                                  .ident_extra = S_INIT("-$"),
                                  .keywords = HL_SH_KEYWORDS,
                                  .keywords_len = ARRAY_LEN(HL_SH_KEYWORDS),
                                  .types = HL_SH_TYPES,
                                  .types_len = ARRAY_LEN(HL_SH_TYPES),
                                  .literals = HL_SH_LITERALS,
                                  .literals_len = ARRAY_LEN(HL_SH_LITERALS)};

// Of each language, by the first byte of a word: bit `len - 1` is set when a
// word of its lists starts with that byte and has that length. A word not in
// it is in no list, and most names are not: it spares the searches. Filled by
// `hl_check_langs`, then only read.
static u32 hl_filters[ARRAY_LEN(HL_LANGS) + 1][256];
static bool hl_filters_ready = false;

__attribute__((warn_unused_result)) static usize
hl_lang_index(const HlLang *lang) {
  if (&HL_LANG_SH == lang) {
    return ARRAY_LEN(HL_LANGS);
  }
  assert(lang >= HL_LANGS && lang < HL_LANGS + ARRAY_LEN(HL_LANGS));
  return (usize)(lang - HL_LANGS);
}

static void hl_filter_add(u32 filter[256], const Bytes *words,
                          usize words_len) {
  for (usize i = 0; i < words_len; i++) {
    assert(words[i].len >= 1 && words[i].len <= 32);
    filter[words[i].data[0]] |= 1u << (words[i].len - 1);
  }
}

static void hl_filter_fill(const HlLang *lang) {
  u32 *const filter = hl_filters[hl_lang_index(lang)];
  hl_filter_add(filter, lang->keywords, lang->keywords_len);
  hl_filter_add(filter, lang->types, lang->types_len);
  hl_filter_add(filter, lang->literals, lang->literals_len);
}

// The helpers below are inline loops, not `memchr` or `memcmp`: the bytes are
// few, and a call per byte of the block costs more than the work.

__attribute__((warn_unused_result)) static bool hl_byte_in(Bytes set, u8 c) {
  for (usize i = 0; i < set.len; i++) {
    if (c == set.data[i]) {
      return true;
    }
  }
  return false;
}

// The first byte first: most tries fail on it.
__attribute__((warn_unused_result)) static bool hl_starts_with(Bytes s,
                                                               Bytes prefix) {
  assert(prefix.len > 0);
  if (s.len < prefix.len || s.data[0] != prefix.data[0]) {
    return false;
  }
  for (usize i = 1; i < prefix.len; i++) {
    if (s.data[i] != prefix.data[i]) {
      return false;
    }
  }
  return true;
}

// As `bytes_order`.
__attribute__((warn_unused_result)) static i32 hl_order(Bytes a, Bytes b) {
  const usize len = a.len < b.len ? a.len : b.len;
  for (usize i = 0; i < len; i++) {
    if (a.data[i] != b.data[i]) {
      return a.data[i] < b.data[i] ? -1 : 1;
    }
  }
  return (a.len > b.len) - (a.len < b.len);
}

__attribute__((warn_unused_result)) static const HlLang *
hl_lang_find(Bytes name) {
  assert(name.data || 0 == name.len);

  usize lo = 0;
  usize hi = ARRAY_LEN(HL_LANGS);
  // Halves each turn.
  for (usize turn = 0; turn < 64 && lo < hi; turn++) {
    const usize mid = lo + (hi - lo) / 2;
    const i32 order = bytes_order(name, HL_LANGS[mid].name);
    if (0 == order) {
      assert(bytes_eq(name, HL_LANGS[mid].name));
      return &HL_LANGS[mid];
    }
    if (order < 0) {
      hi = mid;
    } else {
      lo = mid + 1;
    }
  }
  return NULL;
}

__attribute__((warn_unused_result)) static bool
hl_words_contain(const Bytes *words, usize words_len, Bytes word) {
  assert(words || 0 == words_len);
  assert(word.len > 0);

  usize lo = 0;
  usize hi = words_len;
  // Halves each turn.
  for (usize turn = 0; turn < 64 && lo < hi; turn++) {
    const usize mid = lo + (hi - lo) / 2;
    const i32 order = hl_order(word, words[mid]);
    if (0 == order) {
      return true;
    }
    if (order < 0) {
      hi = mid;
    } else {
      lo = mid + 1;
    }
  }
  return false;
}

static void hl_check_words(const Bytes *words, usize words_len,
                           bool lowercase) {
  assert(words || 0 == words_len);
  for (usize i = 0; i < words_len; i++) {
    assert(words[i].len > 0);
    assert(words[i].len <= HL_WORD_MAX);
    assert(0 == i || bytes_order(words[i - 1], words[i]) < 0);
    // The lookup's order is the same.
    assert(0 == i || hl_order(words[i - 1], words[i]) < 0);
    assert(0 == i || hl_order(words[i], words[i - 1]) > 0);
    assert(0 == hl_order(words[i], words[i]));
    for (usize j = 0; j < words[i].len; j++) {
      assert(!lowercase ||
             words[i].data[j] == char_ascii_to_lower(words[i].data[j]));
    }
  }
}

static void hl_check_lang(const HlLang *lang) {
  assert(lang);
  assert(lang->name.len > 0);
  assert(0 == lang->block_open.len || lang->block_close.len > 0);
  assert(0 == lang->long_string_open.len || lang->long_string_close.len > 0);
  // The second line comment only with a first one.
  assert(lang->line_comments[0].len > 0 || 0 == lang->line_comments[1].len);

  // Only the code family reads the other fields.
  if (HlFamilyCode != lang->family) {
    assert(0 == lang->flags);
    assert(0 == lang->line_comments[0].len);
    assert(0 == lang->block_open.len);
    assert(0 == lang->quotes.len);
    assert(0 == lang->keywords_len + lang->types_len + lang->literals_len);
  }

  // A byte of a name, a quote and a meta prefix are told apart by the byte.
  for (usize i = 0; i < lang->quotes.len; i++) {
    const u8 c = lang->quotes.data[i];
    assert('"' == c || '\'' == c || '`' == c);
    assert(!bytes_contains_byte(lang->ident_extra, c));
  }
  for (usize i = 0; i < lang->ident_extra.len; i++) {
    const u8 c = lang->ident_extra.data[i];
    assert(c > ' ' && c < 0x80);
    assert(!(('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') ||
             char_is_digit_ascii(c) || '_' == c));
    assert(c != lang->meta_prefix);
  }
  assert(0 == lang->meta_prefix ||
         (lang->meta_prefix > ' ' && lang->meta_prefix < 0x80 &&
          !char_is_digit_ascii(lang->meta_prefix) &&
          !char_is_ascii_alphabetic(lang->meta_prefix)));

  const bool lowercase = 0 != (lang->flags & HlFlagCaseInsensitive);
  hl_check_words(lang->keywords, lang->keywords_len, lowercase);
  hl_check_words(lang->types, lang->types_len, lowercase);
  hl_check_words(lang->literals, lang->literals_len, lowercase);
}

// At startup: names and word lists sorted, the fields consistent.
static void hl_check_langs(void) {
  for (usize i = 0; i < ARRAY_LEN(HL_LANGS); i++) {
    assert(0 == i || bytes_order(HL_LANGS[i - 1].name, HL_LANGS[i].name) < 0);
    hl_check_lang(&HL_LANGS[i]);
    assert(&HL_LANGS[i] == hl_lang_find(HL_LANGS[i].name));
  }
  hl_check_lang(&HL_LANG_SH);

  if (!hl_filters_ready) {
    for (usize i = 0; i < ARRAY_LEN(HL_LANGS); i++) {
      hl_filter_fill(&HL_LANGS[i]);
    }
    hl_filter_fill(&HL_LANG_SH);
    hl_filters_ready = true;
  }
}

static void hl_push(HlTokens *tokens, Bytes block, const u8 *start, usize len,
                    HlKind kind) {
  assert(tokens);
  assert(tokens->data);
  assert(len > 0);
  assert(block.data);
  assert(start >= block.data);
  const usize offset = (usize)(start - block.data);
  assert(offset + len <= block.len);
  assert(tokens->len < tokens->cap);
  // In order, and not overlapping.
  assert(0 == tokens->len || tokens->data[tokens->len - 1].start +
                                     tokens->data[tokens->len - 1].len <=
                                 offset);

  tokens->data[tokens->len] =
      (HlToken){.start = offset, .len = len, .kind = kind};
  tokens->len += 1;
}

// Consumes `len` bytes of `*input` as one token.
static void hl_take(HlTokens *tokens, Bytes block, Bytes *input, usize len,
                    HlKind kind) {
  assert(input);
  assert(len <= input->len);
  const usize input_len_before = input->len;
  hl_push(tokens, block, input->data, len, kind);
  bytes_advance(input, len);
  assert(input->len + len == input_len_before);
}

__attribute__((warn_unused_result)) static bool hl_is_ident(const HlLang *lang,
                                                            u8 c) {
  assert(lang);
  return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') ||
         ('0' <= c && c <= '9') || '_' == c || c >= 0x80 ||
         hl_byte_in(lang->ident_extra, c);
}

__attribute__((warn_unused_result)) static bool
hl_is_ident_start(const HlLang *lang, u8 c) {
  return hl_is_ident(lang, c) && !char_is_digit_ascii(c);
}

// The length of the line at the start of `input`, without its `\n`.
__attribute__((warn_unused_result)) static usize hl_line_len(Bytes input) {
  assert(input.len > 0);
  assert(input.data);
  const u8 *const nl = memchr(input.data, '\n', input.len);
  const usize res = nl ? (usize)(nl - input.data) : input.len;
  assert(res <= input.len);
  assert(res == input.len || '\n' == input.data[res]);
  return res;
}

// The previous byte of the block, or `\n` at its start.
__attribute__((warn_unused_result)) static u8 hl_byte_before(Bytes block,
                                                             Bytes input) {
  assert(block.data);
  assert(input.data >= block.data);
  assert(input.data + input.len <= block.data + block.len);
  return input.data > block.data ? input.data[-1] : '\n';
}

// A line comment, or a block comment, nested if the language does.
__attribute__((warn_unused_result)) static bool
hl_lex_comment(const HlLang *lang, Bytes block, Bytes *input,
               HlTokens *tokens) {
  assert(lang);
  assert(input);
  assert(input->len > 0);
  assert(tokens);
  if (lang->block_open.len > 0 && hl_starts_with(*input, lang->block_open)) {
    const bool nested = 0 != (lang->flags & HlFlagNestedComments);
    usize depth = 1;
    usize i = lang->block_open.len;
    // Each turn takes at least one byte. Unclosed, it ends with the block.
    for (usize turn = 0; turn < input->len && i < input->len && depth > 0;
         turn++) {
      const Bytes rest = bytes_subslice(*input, i, input->len);
      if (hl_starts_with(rest, lang->block_close)) {
        depth -= 1;
        i += lang->block_close.len;
      } else if (nested && depth < HL_COMMENT_DEPTH_MAX &&
                 hl_starts_with(rest, lang->block_open)) {
        depth += 1;
        i += lang->block_open.len;
      } else {
        i += 1;
      }
    }
    hl_take(tokens, block, input, i < input->len ? i : input->len,
            HlKindComment);
    return true;
  }

  for (usize i = 0; i < ARRAY_LEN(lang->line_comments); i++) {
    const Bytes prefix = lang->line_comments[i];
    if (0 == prefix.len || !hl_starts_with(*input, prefix)) {
      continue;
    }
    // `#` starts a word in a shell: `a#b` and `/#x` are not comments.
    if ('#' == prefix.data[0] &&
        !char_is_ascii_whitespace(hl_byte_before(block, *input))) {
      continue;
    }
    hl_take(tokens, block, input, hl_line_len(*input), HlKindComment);
    return true;
  }
  return false;
}

// `#include <a>` to the end of the line, `#[attr]` to its `]`, `#word`.
__attribute__((warn_unused_result)) static bool
hl_lex_meta(const HlLang *lang, Bytes block, Bytes *input, bool line_start,
            HlTokens *tokens) {
  assert(lang);
  assert(input);
  assert(input->len > 0);
  assert(tokens);
  const u8 c = input->data[0];
  if (0 != (lang->flags & HlFlagHashLineMeta) && line_start && '#' == c) {
    hl_take(tokens, block, input, hl_line_len(*input), HlKindMeta);
    return true;
  }
  if (0 == lang->meta_prefix || lang->meta_prefix != c || input->len < 2) {
    return false;
  }

  const usize line_len = hl_line_len(*input);
  const usize bracket = ('!' == input->data[1] && input->len > 2) ? 2 : 1;
  assert(bracket < input->len);
  if ('[' == input->data[bracket]) {
    const Bytes line = bytes_take(*input, line_len);
    const u8 *const close = memchr(line.data, ']', line.len);
    hl_take(tokens, block, input,
            close ? (usize)(close - line.data) + 1 : line_len, HlKindMeta);
    return true;
  }
  if (!hl_is_ident_start(lang, input->data[1])) {
    return false;
  }
  usize len = 1;
  for (; len < line_len && hl_is_ident(lang, input->data[len]); len++) {
  }
  hl_take(tokens, block, input, len, HlKindMeta);
  return true;
}

// The length of a string opened by its first byte, `quote`, including the
// closing quote. Unclosed, it runs to the end of the line, or of the block for
// a backtick.
__attribute__((warn_unused_result)) static usize hl_quoted_len(Bytes input,
                                                               u8 quote) {
  assert(input.len > 0);
  assert(quote == input.data[0]);
  const bool backtick = '`' == quote;

  usize i = 1;
  // Each turn takes at least one byte.
  for (usize turn = 0; turn < input.len && i < input.len; turn++) {
    const u8 c = input.data[i];
    if (quote == c) {
      return i + 1;
    }
    if ('\n' == c && !backtick) {
      return i;
    }
    i += ('\\' == c && !backtick && i + 1 < input.len &&
          '\n' != input.data[i + 1])
             ? 2
             : 1;
  }
  // A backtick string, or one ended by the block.
  assert(backtick || !memchr(input.data, '\n', input.len));
  return input.len;
}

// `r"..."`, `r#"..."#`, `br"..."`: zero if `input` starts with none.
__attribute__((warn_unused_result)) static usize hl_rust_raw_len(Bytes input) {
  assert(input.len > 0);
  usize i = ('b' == input.data[0]) ? 1 : 0;
  if (i >= input.len || 'r' != input.data[i]) {
    return 0;
  }
  i += 1;
  usize hashes = 0;
  for (; i < input.len && '#' == input.data[i]; i++) {
    hashes += 1;
  }
  if (i >= input.len || '"' != input.data[i]) {
    return 0;
  }
  i += 1;
  // Each turn takes one byte. Unclosed, it ends with the block.
  for (; i < input.len; i++) {
    if ('"' != input.data[i] || i + 1 + hashes > input.len) {
      continue;
    }
    usize matched = 0;
    for (; matched < hashes && '#' == input.data[i + 1 + matched]; matched++) {
    }
    if (matched == hashes) {
      assert(i + 1 + hashes <= input.len);
      return i + 1 + hashes;
    }
  }
  return input.len;
}

// A Rust char: `'a'`, `'\n'`, `'é'`. Zero for a lifetime, `'a`.
__attribute__((warn_unused_result)) static usize hl_rust_char_len(Bytes input) {
  assert(input.len > 0);
  assert('\'' == input.data[0]);
  if (input.len < 3) {
    return 0;
  }
  if ('\\' == input.data[1]) {
    const usize line_len = hl_line_len(input);
    // After the escaped byte: `'\''`.
    for (usize i = 3; i < line_len; i++) {
      if ('\'' == input.data[i]) {
        return i + 1;
      }
    }
    return 0;
  }
  // One char is at most 4 bytes.
  for (usize i = 2; i <= 5 && i < input.len; i++) {
    const u8 c = input.data[i - 1];
    if ('\'' == c || char_is_ascii_whitespace(c)) {
      return 0;
    }
    if ('\'' == input.data[i]) {
      return i + 1;
    }
  }
  return 0;
}

__attribute__((warn_unused_result)) static bool
hl_lex_string(const HlLang *lang, Bytes block, Bytes *input, HlTokens *tokens) {
  assert(lang);
  assert(input);
  assert(input->len > 0);
  assert(tokens);
  const u8 c = input->data[0];

  if (lang->long_string_open.len > 0 &&
      hl_starts_with(*input, lang->long_string_open)) {
    const Bytes rest =
        bytes_subslice(*input, lang->long_string_open.len, input->len);
    const Find find = bytes_find(rest, lang->long_string_close,
                                 FindOptionsIndexAtNeedleStart);
    hl_take(tokens, block, input,
            find.found ? lang->long_string_open.len + find.idx +
                             lang->long_string_close.len
                       : input->len,
            HlKindString);
    return true;
  }

  if (0 != (lang->flags & HlFlagRustStrings)) {
    const usize raw_len = hl_rust_raw_len(*input);
    if (raw_len > 0) {
      hl_take(tokens, block, input, raw_len, HlKindString);
      return true;
    }
    // `b"..."`, `b'a'`.
    if ('b' == c && input->len > 1 && '"' == input->data[1]) {
      const usize len = 1 + hl_quoted_len(bytes_subslice(*input, 1, input->len),
                                          input->data[1]);
      hl_take(tokens, block, input, len, HlKindString);
      return true;
    }
    if ('b' == c && input->len > 1 && '\'' == input->data[1]) {
      const usize len = hl_rust_char_len(bytes_subslice(*input, 1, input->len));
      if (len > 0) {
        hl_take(tokens, block, input, 1 + len, HlKindString);
        return true;
      }
    }
    if ('\'' == c) {
      const usize len = hl_rust_char_len(*input);
      if (len > 0) {
        hl_take(tokens, block, input, len, HlKindString);
        return true;
      }
      return false;
    }
  }

  if (!hl_byte_in(lang->quotes, c)) {
    return false;
  }
  hl_take(tokens, block, input, hl_quoted_len(*input, c), HlKindString);
  return true;
}

// `1`, `0x1f`, `1.5e3`, `10u64`; `1..2` is two numbers.
__attribute__((warn_unused_result)) static bool
hl_lex_number(Bytes block, Bytes *input, HlTokens *tokens) {
  assert(input);
  assert(input->len > 0);
  assert(tokens);
  if (!char_is_digit_ascii(input->data[0])) {
    return false;
  }
  usize len = 1;
  for (; len < input->len; len++) {
    const u8 c = input->data[len];
    const bool alnum = ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') ||
                       char_is_digit_ascii(c) || '_' == c;
    const bool fraction = '.' == c && len + 1 < input->len &&
                          char_is_digit_ascii(input->data[len + 1]);
    if (!alnum && !fraction) {
      break;
    }
  }
  assert(len <= input->len);
  hl_take(tokens, block, input, len, HlKindString);
  return true;
}

// A name: a token if it is in a list, called, a label or a type by its case.
// Consumed either way.
__attribute__((warn_unused_result)) static bool
hl_lex_word(const HlLang *lang, Bytes block, Bytes *input, bool line_start,
            bool after_paren, HlTokens *tokens) {
  assert(lang);
  assert(input);
  assert(input->len > 0);
  assert(tokens);
  if (!hl_is_ident_start(lang, input->data[0])) {
    return false;
  }
  usize len = 1;
  for (; len < input->len && hl_is_ident(lang, input->data[len]); len++) {
  }
  assert(len <= input->len);
  const Bytes word = bytes_take(*input, len);
  const u8 next = len < input->len ? input->data[len] : 0;

  u8 lower_data[HL_WORD_MAX] = {0};
  Bytes key = word;
  if (0 != (lang->flags & HlFlagCaseInsensitive) && word.len <= HL_WORD_MAX) {
    for (usize i = 0; i < word.len; i++) {
      lower_data[i] = char_ascii_to_lower(word.data[i]);
    }
    key = bytes_make(lower_data, word.len);
  }
  assert(key.len == word.len);

  bool has_lower = false;
  for (usize i = 0; i < word.len; i++) {
    has_lower = has_lower || ('a' <= word.data[i] && word.data[i] <= 'z');
  }
  const bool call_after_paren = 0 != (lang->flags & HlFlagCallAfterParen);
  // `name!(`, a Rust macro.
  const bool macro = 0 != (lang->flags & HlFlagRustStrings) && '!' == next &&
                     len + 1 < input->len &&
                     bytes_contains_byte(S("([{"), input->data[len + 1]);

  assert(hl_filters_ready);
  const bool listed = key.len <= HL_WORD_MAX &&
                      0 != (hl_filters[hl_lang_index(lang)][key.data[0]] &
                            (1u << (key.len - 1)));
  if (listed && hl_words_contain(lang->keywords, lang->keywords_len, key)) {
    hl_take(tokens, block, input, len, HlKindKeyword);
  } else if (listed && hl_words_contain(lang->types, lang->types_len, key)) {
    hl_take(tokens, block, input, len, HlKindType);
  } else if (listed &&
             hl_words_contain(lang->literals, lang->literals_len, key)) {
    hl_take(tokens, block, input, len, HlKindString);
  } else if (call_after_paren ? after_paren : ('(' == next || macro)) {
    hl_take(tokens, block, input, len, HlKindFunction);
  } else if (0 != (lang->flags & HlFlagLabelMeta) && line_start &&
             ':' == next) {
    assert(len + 1 <= input->len);
    hl_take(tokens, block, input, len + 1, HlKindMeta);
  } else if (0 != (lang->flags & HlFlagUpperIsType) && 'A' <= word.data[0] &&
             word.data[0] <= 'Z' && has_lower) {
    hl_take(tokens, block, input, len, HlKindType);
  } else {
    bytes_advance(input, len);
  }
  return true;
}

// The code family, over `input`, a part of `block`.
static void hl_lex_code(const HlLang *lang, Bytes block, Bytes input,
                        HlTokens *tokens) {
  assert(lang);
  assert(HlFamilyCode == lang->family);
  assert(tokens);
  assert(block.data || 0 == input.len);
  assert(0 == input.len || (input.data >= block.data &&
                            input.data + input.len <= block.data + block.len));

  // Only spaces since the last newline.
  bool line_start = true;
  bool after_paren = false;
  const usize len = input.len;
  // Each turn takes at least one byte.
  for (usize turn = 0; turn < len && input.len > 0; turn++) {
    const usize len_before = input.len;
    const u8 c = input.data[0];
    if ('\n' == c) {
      line_start = true;
      after_paren = false;
      bytes_advance(&input, 1);
      continue;
    }
    if (' ' == c || '\t' == c || '\r' == c) {
      bytes_advance(&input, 1);
      continue;
    }

    const bool lexed =
        hl_lex_comment(lang, block, &input, tokens) ||
        hl_lex_meta(lang, block, &input, line_start, tokens) ||
        hl_lex_string(lang, block, &input, tokens) ||
        hl_lex_number(block, &input, tokens) ||
        hl_lex_word(lang, block, &input, line_start, after_paren, tokens);
    if (!lexed) {
      bytes_advance(&input, 1);
    }
    line_start = false;
    after_paren = '(' == c && !lexed;
    assert(input.len < len_before);
  }
  assert(0 == input.len);
}

static void hl_lex_diff(Bytes block, HlTokens *tokens) {
  assert(block.len > 0);
  assert(tokens);
  Bytes rest = block;
  // Each turn takes a line.
  for (usize turn = 0; turn < block.len && rest.len > 0; turn++) {
    const usize line_len = hl_line_len(rest);
    const Bytes line = bytes_take(rest, line_len);
    HlKind kind = HlKindMeta;
    bool marked = true;
    if (bytes_starts_with(line, S("+++ ")) ||
        bytes_starts_with(line, S("--- ")) ||
        bytes_starts_with(line, S("@@")) ||
        bytes_starts_with(line, S("diff ")) ||
        bytes_starts_with(line, S("index "))) {
      // A header: meta, as initialized.
    } else if (bytes_starts_with(line, S("+"))) {
      kind = HlKindAddition;
    } else if (bytes_starts_with(line, S("-"))) {
      kind = HlKindDeletion;
    } else {
      marked = false;
    }
    assert(!marked || line.len > 0);
    if (marked) {
      hl_push(tokens, block, line.data, line.len, kind);
    }
    bytes_advance(&rest, line_len < rest.len ? line_len + 1 : line_len);
  }
  assert(0 == rest.len);
}

static void hl_lex_shell(Bytes block, HlTokens *tokens) {
  assert(block.len > 0);
  assert(tokens);
  const bool session =
      bytes_starts_with(block, S("$ ")) ||
      bytes_find(block, S("\n$ "), FindOptionsIndexAtNeedleStart).found;
  if (!session) {
    hl_lex_code(&HL_LANG_SH, block, block, tokens);
    return;
  }

  Bytes rest = block;
  // Each turn takes a line.
  for (usize turn = 0; turn < block.len && rest.len > 0; turn++) {
    const usize line_len = hl_line_len(rest);
    const Bytes line = bytes_take(rest, line_len);
    if (bytes_starts_with(line, S("$ "))) {
      hl_push(tokens, block, line.data, 1, HlKindMeta);
      hl_lex_code(&HL_LANG_SH, block, bytes_subslice(line, 2, line.len),
                  tokens);
    }
    bytes_advance(&rest, line_len < rest.len ? line_len + 1 : line_len);
  }
}

// The tokens of the whole block, in order and not overlapping. The tokens live
// in `arena`. An error when it is full: the room is the block's size times a
// token's.
__attribute__((warn_unused_result)) static Error
hl_lex(const HlLang *lang, Bytes block, Arena *arena, HlTokens *dst) {
  assert(lang);
  assert(arena);
  assert(dst);
  assert(block.data || 0 == block.len);

  HlTokens tokens = {.cap = block.len};
  if (0 == block.len) {
    *dst = tokens;
    return (Error){.kind = ErrKindNone};
  }
  tokens.data =
      arena_alloc(arena, __alignof__(HlToken), sizeof(HlToken), block.len);
  if (!tokens.data) {
    return (Error){.kind = ErrKindOOM};
  }

  switch (lang->family) {
  case HlFamilyPlain:
    break;
  case HlFamilyCode:
    hl_lex_code(lang, block, block, &tokens);
    break;
  case HlFamilyDiff:
    hl_lex_diff(block, &tokens);
    break;
  case HlFamilyShell:
    hl_lex_shell(block, &tokens);
    break;
  default:
    assert(0 && "unreachable");
  }
  assert(tokens.len <= tokens.cap);
  for (usize i = 0; i < tokens.len; i++) {
    const HlToken token = tokens.data[i];
    assert(token.len > 0);
    assert(token.start + token.len <= block.len);
    assert(0 == i ||
           tokens.data[i - 1].start + tokens.data[i - 1].len <= token.start);
  }
  *dst = tokens;
  return (Error){.kind = ErrKindNone};
}

// Whether a byte of the 8 in `x` is `c`: the lane's top bit, as in "Bit
// Twiddling Hacks". A lane above it can be wrong, never the first one.
__attribute__((warn_unused_result)) static u64 hl_swar_eq(u64 x, u8 c) {
  const u64 ones = 0x0101010101010101ULL;
  const u64 v = x ^ (ones * c);
  return (v - ones) & ~v & (ones << 7);
}

// HTML escaping without `'`, as `sb_append_html_escaped`. Most pieces have
// nothing to escape: 8 bytes are checked at once, then copied as they are.
static void hl_append_escaped(Sb *sb, Bytes text) {
  assert(sb);
  const usize len_before = sb->len;

  usize clean = 0;
  for (; clean + 8 <= text.len; clean += 8) {
    u64 x = 0;
    memcpy(&x, text.data + clean, 8);
    if (0 != (hl_swar_eq(x, '&') | hl_swar_eq(x, '<') | hl_swar_eq(x, '>') |
              hl_swar_eq(x, '"'))) {
      break;
    }
  }
  usize run = 0;
  for (usize i = clean; i < text.len; i++) {
    Bytes entity = {0};
    switch (text.data[i]) {
    case '&':
      entity = S("&amp;");
      break;
    case '<':
      entity = S("&lt;");
      break;
    case '>':
      entity = S("&gt;");
      break;
    case '"':
      entity = S("&quot;");
      break;
    default:
      continue;
    }
    sb_append(sb, bytes_subslice(text, run, i));
    sb_append(sb, entity);
    run = i + 1;
  }
  sb_append(sb, bytes_subslice(text, run, text.len));
  assert(sb->len >= len_before + text.len);
}

static void hl_append_span(Sb *sb, Bytes text, HlKind kind) {
  // Whole, for one append.
  static const Bytes opens[] = {
      [HlKindComment] = S_INIT("<span class=\"hl-c\">"),
      [HlKindKeyword] = S_INIT("<span class=\"hl-k\">"),
      [HlKindString] = S_INIT("<span class=\"hl-s\">"),
      [HlKindType] = S_INIT("<span class=\"hl-t\">"),
      [HlKindFunction] = S_INIT("<span class=\"hl-f\">"),
      [HlKindMeta] = S_INIT("<span class=\"hl-m\">"),
      [HlKindAddition] = S_INIT("<span class=\"hl-a\">"),
      [HlKindDeletion] = S_INIT("<span class=\"hl-d\">"),
  };
  assert(sb);
  assert(text.len > 0);
  assert((usize)kind < ARRAY_LEN(opens));
  sb_append(sb, opens[kind]);
  hl_append_escaped(sb, text);
  sb_append(sb, S("</span>"));
}

// Each line in a `code-line` span, numbered by CSS, with its tokens. A token
// that crosses a newline is closed at the end of the line and opened again on
// the next. A `\r` before a newline is dropped.
static void hl_render(Sb *sb, Bytes block, HlTokens tokens) {
  assert(sb);
  assert(block.data || 0 == block.len);
  assert(tokens.len <= tokens.cap);
  assert(tokens.data || 0 == tokens.len);

  usize t = 0;
  Bytes rest = block;
  Bytes line = {0};
  for (usize i = 0; i <= block.len; i++) {
    if (!bytes_next_line(&rest, &line)) {
      break;
    }
    if (i > 0) {
      sb_append_byte(sb, '\n');
    }
    sb_append(sb, S("<span class=\"code-line\">"));

    assert(line.data >= block.data);
    const usize line_start = (usize)(line.data - block.data);
    const usize line_end = line_start + line.len;
    assert(line_end <= block.len);
    usize pos = line_start;
    // Each token is passed once, here or in a later line.
    for (; t < tokens.len; t++) {
      const HlToken token = tokens.data[t];
      const usize token_end = token.start + token.len;
      if (token_end <= line_start) {
        continue;
      }
      if (token.start >= line_end) {
        break;
      }
      const usize start = token.start > line_start ? token.start : line_start;
      const usize end = token_end < line_end ? token_end : line_end;
      assert(pos <= start);
      hl_append_escaped(sb, bytes_subslice(block, pos, start));
      if (start < end) {
        hl_append_span(sb, bytes_subslice(block, start, end), token.kind);
      }
      pos = end;
      assert(pos <= line_end);
      // Still open: the next line goes on with it.
      if (token_end > line_end) {
        break;
      }
    }
    hl_append_escaped(sb, bytes_subslice(block, pos, line_end));
    sb_append(sb, S("</span>"));
  }
}
