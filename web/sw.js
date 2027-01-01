/* Service worker: keeps a copy of the calculator so it opens without internet.
 * Change VERSION whenever a file changes, so phones download the new copy. */
const VERSION = 'cw184-v2.1.0';
const FILES = [
  './', 'index.html', 'style.css', 'app.js', 'engine.js', 'manifest.webmanifest',
  'icons/icon.svg', 'icons/icon-192.png', 'icons/icon-512.png', 'icons/maskable-512.png', 'icons/icon-180.png',
  'fonts/archivo-latin-400-normal.woff2', 'fonts/archivo-latin-600-normal.woff2', 'fonts/archivo-latin-700-normal.woff2',
  'fonts/martian-mono-latin-400-normal.woff2', 'fonts/martian-mono-latin-600-normal.woff2',
  'fonts/cw-symbols-400.woff2', 'fonts/cw-symbols-700.woff2',
];

self.addEventListener('install', (ev) => {
  ev.waitUntil(caches.open(VERSION).then((c) => c.addAll(FILES)).then(() => self.skipWaiting()));
});

self.addEventListener('activate', (ev) => {
  ev.waitUntil(caches.keys()
    .then((keys) => Promise.all(keys.filter((k) => k !== VERSION).map((k) => caches.delete(k))))
    .then(() => self.clients.claim()));
});

/* the app's own files come from the cache first; anything else goes to the network */
self.addEventListener('fetch', (ev) => {
  const url = new URL(ev.request.url);
  if (ev.request.method !== 'GET' || url.origin !== location.origin) return;
  ev.respondWith(caches.match(ev.request, { ignoreSearch: true }).then((hit) => hit || fetch(ev.request).then((res) => {
    if (res.ok) { const copy = res.clone(); caches.open(VERSION).then((c) => c.put(ev.request, copy)); }
    return res;
  }).catch(() => caches.match('index.html'))));
});
