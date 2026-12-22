# Контент статьи

Каталог для статьи проекта в каталоге Vuesp.

- `vuesp.content.json` — статья проекта (блоки `markdown`, `specs`, `callout`, `gallery`, `steps`, `sources`).
- `images/` — дополнительные изображения статьи в WebP, если понадобятся.
- Изображения текущей галереи лежат в `github/images/screen/`: `dashboard.webp`, `usb.webp`, `gpio.webp`.
- `vuesp.json` в корне проекта содержит `"content": "vuesp.content.json"`.

Правила:

- изображения только WebP; PNG/JPEG конвертируются при загрузке в ЛК;
- в `vuesp.content.json` используйте `gallery` / `media-text`, а не markdown-картинки;
- пути в контенте относительные (например `github/images/screen/dashboard.webp`);
- не ссылаться на несуществующие файлы;

Подробнее: `CREATING_PROJECTS.md`, раздел «Контент статьи».
