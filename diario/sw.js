/* Service worker do Diário Canábico.

   Estratégia:
   · navegação  -> rede primeiro, cache como rede de segurança. Assim uma
                   versão nova entra assim que houver conexão, em vez de o
                   usuário ficar preso a um index velho.
   · resto      -> cache primeiro (ícones e manifest não mudam entre versões),
                   com atualização em segundo plano.

   Trocar VERSAO invalida o cache inteiro no próximo carregamento.
*/
const VERSAO = "diario-v2";
const ESSENCIAIS = [
  "./",
  "./index.html",
  "./manifest.webmanifest",
  "./icons/icon-192.png",
  "./icons/icon-512.png",
  "./icons/icon-maskable-512.png",
  "./icons/apple-touch-icon.png",
  "./icons/favicon-32.png",
  "./icons/favicon-64.png"
];

self.addEventListener("install", function (evento) {
  evento.waitUntil(
    caches.open(VERSAO)
      .then(function (cache) {
        /* addAll falha inteiro se um item falhar; guardamos um a um para que
           um ícone ausente não derrube a instalação do worker. */
        return Promise.all(ESSENCIAIS.map(function (url) {
          return cache.add(new Request(url, { cache: "reload" })).catch(function () {});
        }));
      })
      .then(function () { return self.skipWaiting(); })
  );
});

self.addEventListener("activate", function (evento) {
  evento.waitUntil(
    caches.keys()
      .then(function (chaves) {
        return Promise.all(chaves.map(function (k) {
          return k === VERSAO ? null : caches.delete(k);
        }));
      })
      .then(function () { return self.clients.claim(); })
  );
});

self.addEventListener("fetch", function (evento) {
  const req = evento.request;
  if (req.method !== "GET") return;

  let url;
  try { url = new URL(req.url); } catch (e) { return; }
  if (url.origin !== self.location.origin) return;   // não intercepta terceiros

  if (req.mode === "navigate") {
    evento.respondWith(
      fetch(req)
        .then(function (res) {
          const copia = res.clone();
          caches.open(VERSAO).then(function (c) { c.put(req, copia); }).catch(function () {});
          return res;
        })
        .catch(function () {
          return caches.match(req).then(function (hit) {
            return hit || caches.match("./index.html") || caches.match("./");
          });
        })
    );
    return;
  }

  evento.respondWith(
    caches.match(req).then(function (hit) {
      const rede = fetch(req).then(function (res) {
        if (res && res.status === 200 && res.type === "basic") {
          const copia = res.clone();
          caches.open(VERSAO).then(function (c) { c.put(req, copia); }).catch(function () {});
        }
        return res;
      }).catch(function () { return hit; });
      return hit || rede;
    })
  );
});

/* Tocar no aviso traz o app para a frente em vez de abrir outra janela. */
self.addEventListener("notificationclick", function (evento) {
  evento.notification.close();
  evento.waitUntil(
    self.clients.matchAll({ type: "window", includeUncontrolled: true })
      .then(function (janelas) {
        for (let i = 0; i < janelas.length; i++) {
          if ("focus" in janelas[i]) return janelas[i].focus();
        }
        if (self.clients.openWindow) return self.clients.openWindow("./");
      })
  );
});
