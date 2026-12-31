// Lets the app open without internet. Always prefers the newest version when online.
const CACHE = 'bonda-v3';
const FILES = ['./', 'mqtt.min.js', 'manifest.webmanifest', 'icons/icon-192.png', 'icons/face-0.png', 'icons/face-1.png', 'icons/face-2.png', 'icons/face-3.png'];

self.addEventListener('install', e => { self.skipWaiting(); e.waitUntil(caches.open(CACHE).then(c => c.addAll(FILES))); });
self.addEventListener('activate', e => e.waitUntil(self.clients.claim()));
self.addEventListener('fetch', e => {
  if (e.request.method !== 'GET' || new URL(e.request.url).origin !== location.origin) return;
  e.respondWith(fetch(e.request).then(r => {
    if (r.ok) { const copy = r.clone(); e.waitUntil(caches.open(CACHE).then(c => c.put(e.request, copy))); }
    return r;
  }).catch(async () => (await caches.match(e.request, { ignoreSearch: true })) || Response.error()));
});
