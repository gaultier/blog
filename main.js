location.origin.includes("github") || (new EventSource("/blog/live-reload").onmessage = () => location.reload());

// Highlight.js and its languages only load on pages with code.
async function highlightCode(blocks) {
  const [hljs, cmake, scheme, x86asm, dockerfile] = (await Promise.all([
    import('./highlight.min.js'),
    import('./cmake.min.js'),
    import('./scheme.min.js'),
    import('./x86asm.min.js'),
    import('./dockerfile.min.js'),
  ])).map((m) => m.default);

  hljs.registerLanguage("cmake", cmake);
  hljs.registerLanguage("scheme", scheme);
  hljs.registerLanguage("x86asm", x86asm);
  hljs.registerLanguage("dockerfile", dockerfile);
  hljs.registerLanguage("odin", function(e) {
    return {
      aliases: ["odin", "odinlang", "odin-lang"],
      keywords: {
        keyword: "auto_cast bit_field bit_set break case cast context continue defer distinct do dynamic else enum fallthrough for foreign if import in map matrix not_in or_else or_return package proc return struct switch transmute type_of typeid union using when where",
        literal: "true false nil",
        built_in: "abs align_of cap clamp complex conj expand_to_tuple imag jmag kmag len max min offset_of quaternion real size_of soa_unzip soa_zip swizzle type_info_of type_of typeid_of"
      },
      illegal: "</",
      contains: [e.C_LINE_COMMENT_MODE, e.C_BLOCK_COMMENT_MODE, {
        className: "string",
        variants: [e.QUOTE_STRING_MODE, {
          begin: "'",
          end: "[^\\\\]'"
        }, {
          begin: "`",
          end: "`"
        }]
      }, {
        className: "number",
        variants: [{
          begin: e.C_NUMBER_RE + "[ijk]",
          relevance: 1
        }, e.C_NUMBER_MODE]
      }]
    }
  });

  hljs.registerLanguage("awk", function() {
    return {
      aliases: ["awk", "awklang", "awk-lang"],
      keywords: {
        keyword: "if else print break printf while for in return skip BEGIN END",
        literal: "",
        built_in: ""
      },
      illegal: "</",
      contains: [ hljs.COMMENT('#', '$'), ]
    }
  });

  hljs.registerLanguage("dtrace", function() {
    return {
      aliases: ["d", "dtracelang", "dtrace-lang"],
      keywords: {
        keyword: "if else self this BEGIN END typedef struct uintptr_t uint8_t uint16_t uint32_t uint64_t intptr_t int8_t int16_t int32_t int64_t size_t void",
        literal: "",
        built_in: "trace copyin copyinstr stringof uregs print printf exit rindex strlen quantize lquantize timestamp execname pid $target io start args"
      },
      illegal: "</",
      contains: [ hljs.COMMENT('//', '$'), ]
    }
  });

  for (const el of blocks) {
    // From the text: the generator's line spans go, and come back after.
    el.textContent = el.textContent;
    hljs.highlightElement(el);
    wrapLines(el);
  }
}

// Wrap each line of a code block in a span, for its number: a highlighting
// span that a line ends inside is closed there, and opened again on the next.
function wrapLines(code) {
  const open = [];
  code.innerHTML = code.innerHTML.split('\n').map((line) => {
    const reopened = open.join('');
    for (const [tag] of line.matchAll(/<span[^>]*>|<\/span>/g)) {
      if (tag === '</span>') {
        open.pop();
      } else {
        open.push(tag);
      }
    }
    return '<span class="code-line">' + reopened + line + '</span>'.repeat(open.length) + '</span>';
  }).join('\n');
}

const codeBlocks = document.querySelectorAll('pre > code');
if (codeBlocks.length > 0) {
  // Should highlight.js fail to load, the generator's lines stay.
  highlightCode(codeBlocks).catch(console.error);
}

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
