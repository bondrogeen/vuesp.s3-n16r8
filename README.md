# vuesp.s3-n16r8

Прошивка Vuesp для универсальной платы **ESP32-S3-DevKitC-1 N16R8** (16 МБ Quad SPI flash, 8 МБ Octal SPI PSRAM) со встроенным WS2812, таблицей свободных GPIO и USB OTG device-режимами на нативном Type-C. Подходит для оригинальной платы и клонов с двумя USB Type-C.

Проект собран на базе [Vuesp](https://github.com/bondrogeen/vuesp) (шаблон **6.11.0**): прошивка **6.11.0** PlatformIO + web UI **6.11.0** на Vue 3 и `vuesp-components@6.6.0`.

## Документация

Подробное описание платы, распиновка, USB-порты и USB OTG, ScriptRunner, протокол и ограничения — в [DOCS.md](./DOCS.md).

## Особенности

- **ESP32-S3-WROOM-1 N16R8**: 16 МБ Quad SPI flash и 8 МБ Octal SPI PSRAM, окружение PlatformIO `esp32-s3`, разделы `default_16MB.csv`.
- **Два USB Type-C**: USB-UART через мост QinHeng `1a86:55d3` (CH343/CH9102 class, UART0, `Serial` и прошивка) и нативный USB OTG/TinyUSB (GPIO19/20, device-режимы).
- **USB OTG device-режимы**: `off` (по умолчанию), `cdc`, `hid_keyboard`, `hid_mouse`, `hid_keyboard_mouse`, `msc` (RAM-диск FAT12 32 КБ с `README.TXT`), `vendor` (bulk echo + WebUSB), `composite` (CDC + HID keyboard + HID mouse + MSC), `msc_littlefs` (FAT 4 МиБ в PSRAM поверх LittleFS с синхронизацией) и `uart_bridge` (USB CDC ACM ↔ UART1 с авто-сбросом EN/BOOT); страница `/device/usb/`, HTTP API `/api/usb*` и функции ScriptRunner `usbType`, `usbKey`, `usbMouseMove`, `usbMouseClick`.
- **Встроенный WS2812**: палитра `rgb.led` на dashboard, поле `$device.rgb`, функция ScriptRunner `rgb(color)` / `rgb(r, g, b)`; выключение пустой строкой или `off`.
- **24 свободных GPIO** в `ports[]`, на странице `/device/gpio/` и на dashboard (по умолчанию `PORT_INPUT`, без прерываний).
- Стандартные возможности Vuesp: dashboard, GPIO, Settings, LittleFS-файловый менеджер, ScriptRunner (студия `/script/`), discovery, WebSocket и OTA.
- Без Modbus, Serial-консоли UART2, Ethernet и SD-карты — эти подсистемы выключены в `vuesp.config.yaml`; встроенного DAC на ESP32-S3 нет.

## Плата

| Параметр | Значение |
| --- | --- |
| MCU | ESP32-S3 (QFN56) rev v0.2, кварц 40 МГц, 3.3 В |
| Модуль | ESP32-S3-WROOM-1 N16R8: 16 МБ Quad SPI flash, 8 МБ Octal SPI PSRAM |
| RGB | WS2812, 1 светодиод; `VUESP_RGB_GPIO=48` (v1.0 и большинство клонов), GPIO38 на v1.1 |
| Свободные GPIO | 24 порта (по умолчанию): 1, 2, 4–18, 21, 38–42, 47 |
| USB | два USB Type-C: USB-UART (QinHeng `1a86:55d3`, UART0) и нативный USB OTG/TinyUSB (GPIO19/20) |
| Питание | 5 В USB |
| Сеть | Wi-Fi 2.4 ГГц, Bluetooth LE |

## Важно про WS2812

По умолчанию LED подключён к **GPIO48**. На ревизии ESP32-S3-DevKitC-1 **v1.1** и части клонов он распаян на **GPIO38**. Для такой платы:

- поменяйте `-D VUESP_RGB_GPIO=48` на `-D VUESP_RGB_GPIO=38` в `platformio.ini`;
- пересоберите прошивку — таблица портов автоматически исключит занятый пин и освободит GPIO48;
- поправьте плитки в `vue/json/dashboard.json`: удалите `ports.38` и добавьте `ports.48` (при возврате на GPIO48 — наоборот).

Порядок цветов WS2812B — GRB; при несовпадении цветов проверьте распайку/тип светодиода и поменяйте порядок байтов в `src/leds/leds.cpp` (`const uint8_t bytes[3] = {g, r, b};`).

## USB-порты и прошивка

У платы два USB Type-C:

- **USB-UART** — мост QinHeng `1a86:55d3` (CH343/CH9102 class), подключён к UART0 (GPIO43/44). Используется для прошивки и монитора `Serial` (`ARDUINO_USB_CDC_ON_BOOT=0`); при USB-проверке на Linux определился как `/dev/ttyACM1`.
- **USB** — нативный USB ESP32-S3 (GPIO19/20), отдан под TinyUSB device (USB OTG): интерфейсы зависят от выбранного режима (CDC, HID, MSC, Vendor, composite). При `off` TinyUSB device не запускается и OTG-интерфейсы не создаются, но нативный порт может оставаться видимым как аппаратный `Espressif USB JTAG/serial debug unit` (USB Serial/JTAG ESP32-S3).

Прошивка переведена на OTG: `ARDUINO_USB_MODE=0`, `ARDUINO_USB_CDC_ON_BOOT=0`, `ARDUINO_USB_MSC_ON_BOOT=0`, `ARDUINO_USB_DFU_ON_BOOT=0`, `build_unflags = -DARDUINO_USB_MODE=1`. Переключение между OTG и режимом USB Serial/JTAG (`ARDUINO_USB_MODE=1`) — только пересборкой прошивки.

Имя порта может отличаться (`/dev/ttyACM0`, `/dev/ttyACM1`, `COMx`). Заливка (пример для USB-UART):

```bash
pio run -e esp32-s3 -t upload --upload-port /dev/ttyACM1
pio run -e esp32-s3 -t uploadfs --upload-port /dev/ttyACM1
pio device monitor -e esp32-s3 -p /dev/ttyACM1
```

Без `--upload-port` PlatformIO выберет порт автоматически. `uploadfs` пересоздаёт LittleFS и стирает `/tmp/config.bin` (включая выбранный USB-режим) и пользовательские скрипты `/www/scripts.bc`. Скорость монитора 115200, заливки 921600.

## USB OTG

Режим USB OTG хранится в `ConfigStore` (ключ `usb`, `CONFIG_USB_VERSION=1`), по умолчанию `off`. Смена режима через `/device/usb/` или `POST /api/usb/mode?mode=...` сохраняет настройку и перезагружает устройство (~600 мс): набор USB-интерфейсов фиксируется на старте.

| Режим | Product | Интерфейсы нативного USB |
| --- | --- | --- |
| `off` | — | выключено (по умолчанию) |
| `cdc` | `vuesp USB CDC` | CDC ACM, эхо |
| `hid_keyboard` | `vuesp USB HID Keyboard` | HID keyboard |
| `hid_mouse` | `vuesp USB HID Mouse` | HID mouse |
| `hid_keyboard_mouse` | `vuesp USB HID Keyboard + Mouse` | HID keyboard + mouse |
| `msc` | `vuesp USB MSC RAMDisk` | Mass Storage: FAT12 RAM-диск 32 КБ с `README.TXT` |
| `vendor` | `vuesp USB Vendor` | Vendor class + WebUSB, bulk echo |
| `composite` | `vuesp USB Composite` | CDC + HID keyboard + HID mouse + MSC |
| `msc_littlefs` | `vuesp USB MSC LittleFS` | Mass Storage: FAT 4 МиБ в PSRAM, копия LittleFS целиком (включая `/tmp`) |
| `uart_bridge` | `vuesp USB-UART Bridge` | CDC ACM ↔ UART1 (TX/RX) + авто-сброс (EN/BOOT); пины — `usb.uartBridge` в `vuesp.config.yaml` (по умолчанию TX 17, RX 18, EN 4, BOOT 5) |

В режиме `msc_littlefs` в PSRAM создаётся RAM-образ FAT размером 4 МиБ (FatFs + кастомный diskio), в который при входе в режим копируется LittleFS целиком, включая `/tmp` (например `/tmp/config.bin`). Хост видит 4-МБ накопитель с FAT-разделом (`sda1`). Изменения с ПК переносятся в LittleFS синхронизацией FAT → LittleFS: при `START/STOP` stop/eject (отложенно через loop), вручную через `POST /api/usb/msc/sync` (или кнопкой на странице) и перед сменой режима/перезагрузкой. Синхронизация создаёт/обновляет файлы и каталоги и удаляет отсутствующие в FAT.

В режиме `uart_bridge` плата работает как USB-UART переходник для прошивки внешних 3.3-В UART-целей (UART0/UART целей, не USB host):

- UART1: **TX = GPIO17** → RX цели, **RX = GPIO18** ← TX цели (по умолчанию; задаются `usb.uartBridge.tx`/`rx` в `vuesp.config.yaml`); GND общий, уровни 3.3 В (не 5 В); TX/RX перекрёстно.
- Авто-сброс: **EN = GPIO4** → EN/RESET цели, **BOOT/IO0 = GPIO5** → BOOT/IO0 цели (по умолчанию; задаются `usb.uartBridge.en`/`boot` в `vuesp.config.yaml`); DTR/RTS USB CDC управляют EN/BOOT как в esptool ClassicReset. При старте и отключении оба выхода HIGH.
- Скорость UART1 меняется по line coding USB CDC (115200/460800/921600 и др.), по умолчанию 115200 8N1.
- Пока активен режим, пины моста (`usb.uartBridge.tx/rx/en/boot`, по умолчанию 17/18/4/5) отключены в портах Vuesp (`PORT_NONE`/`GPIO_DISABLED_ON`).
- Пример заливки с ПК: `pio run -e <env> -t upload --upload-port /dev/ttyACM0` или `esptool.py --port /dev/ttyACM0 --baud 921600 write_flash ...`.

Производитель — `vuesp`; VID:PID TinyUSB по умолчанию — `303a:0002` (проверяйте `lsusb`). В режиме `vendor` включены WebUSB (`https://vuesp.ru/`) и эхо bulk-данных; tty-порта нет.

Страница `/device/usb/` (пункт меню **USB**): статус подключения и текущий режим, выбор режима, «Применить и перезагрузить», предупреждение о перезагрузке, кнопка «Синхронизировать LittleFS» (при активном `msc_littlefs`), подсказка по пинам (при `uart_bridge`) и HID-демо (текст, `dx`/`dy`, клики мышью).

HTTP API:

```bash
curl 'http://<ip>/api/usb'                                   # статус: mode, modeId, connected
curl -X POST 'http://<ip>/api/usb/mode?mode=hid_keyboard_mouse'  # сохранить и перезагрузить
curl -X POST 'http://<ip>/api/usb/msc/sync'                  # синхронизировать FAT → LittleFS (режим msc_littlefs)
curl -X POST 'http://<ip>/api/usb/hid/type?text=hello'
curl -X POST 'http://<ip>/api/usb/hid/mouse?dx=20&dy=0'
curl -X POST 'http://<ip>/api/usb/hid/click?button=0'        # 0 left, 1 right, 2 middle
```

ScriptRunner: `usbType(text)` (id 16), `usbKey(code, modifier?)` (id 17, `1=Ctrl, 2=Shift, 4=Alt, 8=GUI`), `usbMouseMove(dx, dy)` (id 18), `usbMouseClick(button?)` (id 19, `0=left, 1=right, 2=middle`); возвращают `0`, если HID-интерфейс не активен. Пример — `config/modules/usb/examples/usb_demo.js`.

Учебные примеры TinyUSB (CDC/HID/MSC/Vendor/Composite) лежат отдельным проектом в `examples/usb-otg/` ([README](./examples/usb-otg/README.md)), проверены на плате; в основную сборку и CI не входят. Заливка примеров заменяет прошивку Vuesp, после чего основной проект нужно прошить заново.

## Сборка

Проверки и web UI:

```bash
cd vue
npm ci
npm run check
npm run bytecode:check
npm run test:script
npm run tests
npm run build-web
```

Прошивка и файловая система (окружение `esp32-s3`):

```bash
cd ..
pio run -e esp32-s3
pio run -e esp32-s3 -t buildfs
```

`build/esp32-s3/firmware.bin` — прошивка, `build/esp32-s3/littlefs.bin` — образ LittleFS (web собирается в `data/www`).

## Ограничения

- **USB OTG**: `msc` — RAM-диск 32 КБ FAT12 (изменения теряются при перезагрузке/переподключении); `msc_littlefs` — 4 МиБ FAT-образ в PSRAM с синхронизацией FAT → LittleFS (без PSRAM или при ошибке FatFs диск не монтируется). Ограничения `msc_littlefs`: FAT нечувствителен к регистру, LittleFS чувствителен; удаление `/www` или `/tmp/config.bin` на ПК удалит их и из LittleFS; синхронизация во время активной записи с ПК может кратковременно блокировать USB-колбэки; автоматическая синхронизация при обычном unmount зависит от того, отправляет ли ОС START/STOP, поэтому надёжнее кнопка синхронизации или смена режима/перезагрузка. `uart_bridge` — только UART-цели с 3.3-В логикой и общим GND, не USB host; авто-сброс через EN/BOOT работает только если цель подключена по этим линиям и загрузчик поддерживает DTR/RTS-последовательность (для нативного USB целей BOOT замыкают вручную); скорость UART1 следует line coding USB CDC, по умолчанию 115200 8N1; режим проверен на перечисление USB CDC ACM и отсутствие перезагрузки ESP32-S3 при DTR/RTS, но не проверялся на реальной плате-цели. Host-режим не реализован (нужны внешний VBUS и отдельный стек); переключение между `ARDUINO_USB_MODE=1` (USB Serial/JTAG) и OTG — только пересборкой; `composite` занимает почти все endpoints; HID-команды и демо управляют реальным ПК, используйте осознанно (лучше тестовая машина/VM); смена режима требует перезагрузки (~600 мс).
- **Проверка на железе**: прошивка прошита, проверены USB OTG-режимы — CDC echo, переключение режимов, перечисление HID keyboard/mouse и API, MSC RAM-диск, vendor, composite (CDC echo, MSC `README.TXT`, интерфейсы); HID-печать и движение подтверждены через API (`state: true`). Для `msc_littlefs` проверены перечисление, монтирование `sda1` 4 МБ FAT, видимость `/www` и `/tmp/config.bin`, запись файла с ПК, ручная синхронизация и синхронизация перед сменой режима (файл появляется в LittleFS, `/api/fs?file=...`). `uart_bridge` проверен на перечисление USB CDC ACM и отсутствие перезагрузки ESP32-S3 при DTR/RTS, но не проверялся на реальной плате-цели. Не проверялись: GPIO, WS2812 (пин и порядок цветов), OTA и WebSocket.
- нет microSD, Modbus, Serial-консоли UART2 и Ethernet (`features.modbus`, `features.serial`, `features.ethernet` — `false`); используется только LittleFS;
- нет встроенного DAC; ADC помечен у GPIO 1–18;
- пин WS2812 и порядок цветов зависят от ревизии платы.

## Публикация, версии и лицензия

- Репозиторий: <https://github.com/bondrogeen/vuesp.s3-n16r8>
- Релизы: <https://github.com/bondrogeen/vuesp.s3-n16r8/releases>
- Метаданные каталога: `vuesp.json`; контент страницы: `vuesp.content.json`
- Версии: прошивка `6.11.0`, web UI `6.11.0`, `vuesp-components@6.6.0`
- Лицензия: MIT

Изображения каталога: `github/images/logo.webp`, `github/images/cover.webp`; скриншоты: `github/images/screen/dashboard.webp`, `github/images/screen/usb.webp`, `github/images/screen/gpio.webp`.

## Источники

- [ESP32-S3-DevKitC-1 v1.1 User Guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)
- [ESP32-S3-DevKitC-1 v1.0 User Guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.0.html)
- [ESP32-S3-WROOM-1/WROOM-1U Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf)
- [ESP32-S3 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf)
- [TinyUSB](https://github.com/hathach/tinyusb)
- [WebUSB API (MDN)](https://developer.mozilla.org/en-US/docs/Web/API/USB)
- [Vuesp](https://github.com/bondrogeen/vuesp)
- [Документация Vuesp](https://docs.vuesp.ru)

## Обновление шаблона

`npm run sync:check` — сравнение с шаблоном, `npm run sync` — применение безопасных изменений.
