# Diário Canábico

Diário de consumo de cannabis: registra sessões, acompanha gastos e responde
perguntas em voz alta. Funciona offline e instala na tela inicial do celular.

Tudo fica no navegador do aparelho — não há servidor, não há conta, nada sai
para lugar nenhum.

## Arquivos

| arquivo | o que é |
|---|---|
| `index.html` | o app inteiro: interface, gráficos, assistente. Um arquivo só, sem dependências. |
| `manifest.webmanifest` | identidade do app para o sistema: nome, ícones, cor, atalhos. |
| `sw.js` | service worker: guarda o app em cache para abrir offline. |
| `icons/` | ícones do app (192, 512, maskable, apple-touch) e os SVGs que os geraram. |

Todos os caminhos são relativos, então a pasta funciona em qualquer subdiretório
de qualquer domínio.

## Publicar

Precisa de **HTTPS** — sem isso o navegador não registra o service worker e o app
não instala. GitHub Pages já serve em HTTPS:

1. No GitHub: **Settings → Pages**
2. Em *Source*, escolha a branch (`main` depois do merge) e a pasta `/ (root)`
3. Salve e espere a publicação

O app fica em:

```
https://<usuario>.github.io/<repositorio>/diario/
```

Para testar na sua máquina antes:

```bash
cd diario
python3 -m http.server 8000
# abra http://localhost:8000  — localhost conta como origem segura
```

## Instalar no celular

Abra o endereço no **Chrome (Android)** e toque em **Instalar app** na barra
lateral — ou no menu ⋮ → *Instalar aplicativo*. Ao aceitar, ele pede permissão
para os avisos.

No **iPhone** é pelo Safari: Compartilhar → *Adicionar à Tela de Início*. O iOS
instala o app, mas não dá suporte a notificação web da mesma forma.

## Sobre os avisos

O que funciona: a resposta do assistente chega como aviso na bandeja do sistema,
com o app aberto ou em segundo plano.

O que **não** funciona: aviso com o app totalmente fechado. Isso é *push* de
verdade e exige um servidor mandando a mensagem (Web Push + VAPID). Um app sem
backend não tem como. Se um dia quiser isso, é preciso subir um servidor de push.

## Trocar o ícone

Há três SVGs de origem, cada um para uma faixa de tamanho:

| origem | usada em | por quê |
|---|---|---|
| `icon.svg` | 180 px pra cima | desenho completo: folha, cifrão e o visor `R$420` |
| `icon-maskable.svg` | 512 maskable | mesmo desenho recuado para os 80% centrais |
| `icon-small.svg` | 32 e 64 px | **só a folha** — nesse tamanho qualquer texto vira borrão |

Para usar uma arte própria, substitua os PNGs mantendo nomes e tamanhos:

- `icon-192.png` — 192×192
- `icon-512.png` — 512×512
- `icon-maskable-512.png` — 512×512, **com o desenho dentro dos 80% centrais**,
  porque o Android recorta as bordas em círculo ou squircle
- `apple-touch-icon.png` — 180×180
- `favicon-32.png` / `favicon-64.png` — versão simplificada, sem texto

Depois **suba a `VERSAO` em `sw.js`** (`diario-v2` → `diario-v3`). Sem isso os
aparelhos que já instalaram continuam servindo os ícones antigos do cache.

## Guardar seus registros

Não existe backup automático. Os dados vivem no armazenamento local do navegador
daquele aparelho — limpar os dados do navegador, ou desinstalar o app, apaga o
histórico sem volta.
