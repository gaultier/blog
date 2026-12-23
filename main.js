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
