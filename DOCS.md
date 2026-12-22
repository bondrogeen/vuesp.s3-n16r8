# ESP32-S3 N16R8 — универсальная плата с WS2812, свободными GPIO и USB OTG

**Коротко:** `vuesp.s3-n16r8` — прошивка Vuesp **6.10.0** (шаблон **6.10.0**) для универсальной платы **ESP32-S3-DevKitC-1 N16R8** (оригинал или клон с двумя USB Type-C) на модуле **ESP32-S3-WROOM-1 N16R8**: 16 МБ Quad SPI flash, 8 МБ Octal SPI PSRAM, встроенный WS2812, 24 свободных GPIO и USB OTG device-режимы на нативном Type-C (TinyUSB). Web UI — **6.10.0** на Vue 3 и `vuesp-components@6.6.0`.

## Что это за устройство

ESP32-S3-DevKitC-1 N16R8 — универсальная отладочная плата без специализированной периферии: на ней есть только ESP32-S3-WROOM-1 N16R8, встроенный WS2812, два USB Type-C (USB-UART и нативный USB) и розетка GPIO. Прошивка Vuesp даёт локальный web UI, GPIO-порты, dashboard, ScriptRunner, LittleFS, discovery, WebSocket, OTA и USB OTG device-режимы (CDC, HID, MSC, MSC поверх LittleFS, Vendor, composite, UART-мост USB CDC ↔ UART1) через TinyUSB.

> **Ревизия платы.** Пин встроенного WS2812 зависит от ревизии: у ESP32-S3-DevKitC-1 **v1.0** и большинства клонов это **GPIO48**, у **v1.1** — **GPIO38**. Проект по умолчанию собран под GPIO48 (`VUESP_RGB_GPIO=48`). Если LED не загорается или неверно реагирует на `rgb()`, проверьте распайку и ревизию платы; способ смены пина — в разделе «Смена пина WS2812».

На плате **нет** microSD, дисплея, реле, RTC, RS485, Ethernet и DAC. Wi-Fi только 2.4 ГГц, Bluetooth LE.

## Характеристики

| Параметр | Значение |
| --- | --- |
| Микроконтроллер | ESP32-S3 (QFN56) rev v0.2 (определено по USB), Xtensa LX7, кварц 40 МГц |
| Модуль | ESP32-S3-WROOM-1 N16R8 |
| Flash | 16 МБ Quad SPI flash (`board_build.flash_size = 16MB`, `flash_mode = dio`, `default_16MB.csv`) |
| PSRAM | 8 МБ Octal SPI PSRAM (`psram_type = opi`, `memory_type = qio_opi`, `BOARD_HAS_PSRAM`) |
| Напряжение | 3.3 В (flash по данным USB-проверки), питание платы 5 В USB |
| USB | два USB Type-C: USB-UART мост QinHeng `1a86:55d3` (CH343/CH9102 class, UART0, `Serial`) и нативный USB OTG/TinyUSB (GPIO19/20) |
| USB device-режимы | `off` (по умолчанию), `cdc`, `hid_keyboard`, `hid_mouse`, `hid_keyboard_mouse`, `msc` (RAM-диск FAT12 32 КБ), `vendor` (bulk echo + WebUSB), `composite` (CDC + HID keyboard + HID mouse + MSC), `msc_littlefs` (FAT 4 МиБ в PSRAM поверх LittleFS), `uart_bridge` (USB CDC ACM ↔ UART1 + авто-сброс) |
| Встроенный светодиод | WS2812 (1 светодиод), `VUESP_RGB_GPIO=48` по умолчанию, GPIO38 на v1.1; порядок GRB |
| Свободные GPIO | 24 порта (по умолчанию): 1, 2, 4–18, 21, 38–42, 47 |
| Сеть | Wi-Fi 2.4 ГГц, Bluetooth LE |
| Среда | PlatformIO `espressif32@7.0.1`, `board = esp32-s3-devkitc-1`, `framework = arduino`, env `esp32-s3` |
| USB-стек | TinyUSB device: `ARDUINO_USB_MODE=0`, `ARDUINO_USB_CDC_ON_BOOT=0`, `ARDUINO_USB_MSC_ON_BOOT=0`, `ARDUINO_USB_DFU_ON_BOOT=0`, `build_unflags = -DARDUINO_USB_MODE=1` |
| Версии | firmware 6.10.0, web 6.10.0, `vuesp-components@6.6.0` |
| Зависимости | `ESP32Async/AsyncTCP@3.5.0`, `ESP32Async/ESPAsyncWebServer@3.12.1`, `paulstoffregen/OneWire@2.3.8` |

## USB-порты и прошивка

У платы два разъёма USB Type-C:

- **USB-UART** — через мост QinHeng `1a86:55d3` (класс CH343/CH9102), подключён к UART0 (GPIO43/44). Удобен для заливки и доступа к UART0; при USB-проверке на Linux определился как `/dev/ttyACM1`. Поскольку прошивка собрана с `ARDUINO_USB_CDC_ON_BOOT=0`, именно здесь теперь `Serial` и логи загрузки (монитор 115200).
- **USB** — нативный USB ESP32-S3 (GPIO19/20), отдан под TinyUSB device. Интерфейсы зависят от выбранного USB OTG-режима (см. раздел «USB OTG»). При `off` (по умолчанию) TinyUSB device не запускается и OTG-интерфейсы не создаются, но нативный порт может оставаться видимым как аппаратный `Espressif USB JTAG/serial debug unit` (USB Serial/JTAG ESP32-S3).

Проверка порта в Linux:

```bash
lsusb | grep -iE '1a86:55d3|303a:'   # USB-UART мост QinHeng и нативное устройство TinyUSB
ls /dev/ttyACM*
```

Заливка (пример для USB-UART; подставьте свой порт):

```bash
pio run -e esp32-s3 -t upload --upload-port /dev/ttyACM1
pio run -e esp32-s3 -t uploadfs --upload-port /dev/ttyACM1
pio device monitor -e esp32-s3 -p /dev/ttyACM1
```

Без `--upload-port` PlatformIO выберет порт автоматически. Если плата не входит в загрузчик автоматически, зажмите **BOOT** (GPIO0), нажмите и отпустите **RESET**, затем отпустите BOOT. Скорость монитора 115200, скорость заливки 921600.

`uploadfs` пересоздаёт LittleFS целиком и стирает `/tmp/config.bin` (настройки Wi-Fi, портов, цвет LED и выбранный USB OTG-режим) и пользовательские скрипты `/www/scripts.bc`. Для обновления по сети используйте `/api/update` и `/api/fs`.

### Идентификация по USB

При USB-проверке платы определены: ESP32-S3 (QFN56) rev v0.2, кварц 40 МГц, 8 МБ PSRAM, 16 МБ flash (quad), напряжение flash 3.3 В; USB-UART мост QinHeng `1a86:55d3`. Прошивка Vuesp прошита на плату; проверка USB OTG-режимов и остальной периферии — в разделе «Проверка на железе».

## USB OTG (device)

Прошивка переведена на TinyUSB в device-режиме: нативный Type-C (GPIO19/20) выступает USB-устройством, а USB-UART мост остаётся каналом прошивки и `Serial`. Реализация — `src/usb/usb.cpp`, `src/usb/usb_msc_littlefs.cpp`, `src/usb/usb_http.cpp`, модуль `config/modules/usb.yaml` (`features.usb: true`).

### Режимы

Режим — одно значение `UsbMode`; всего 10 вариантов:

| Режим | Product | Интерфейсы нативного USB | Примечание |
| --- | --- | --- | --- |
| `off` | — | нет | по умолчанию; TinyUSB не запускается |
| `cdc` | `vuesp USB CDC` | CDC ACM | эхо принятых байт обратно в CDC |
| `hid_keyboard` | `vuesp USB HID Keyboard` | HID keyboard | ввод текста и клавиш через API/скрипты |
| `hid_mouse` | `vuesp USB HID Mouse` | HID mouse | движение и клики через API/скрипты |
| `hid_keyboard_mouse` | `vuesp USB HID Keyboard + Mouse` | HID keyboard + HID mouse | один HID-интерфейс, оба устройства |
| `msc` | `vuesp USB MSC RAMDisk` | Mass Storage | RAM-диск FAT12 32 КБ с `README.TXT` |
| `vendor` | `vuesp USB Vendor` | Vendor class + WebUSB | bulk echo; URL WebUSB `https://vuesp.ru/` |
| `composite` | `vuesp USB Composite` | CDC + HID keyboard + HID mouse + MSC | занимает почти все endpoints ESP32-S3 |
| `msc_littlefs` | `vuesp USB MSC LittleFS` | Mass Storage | FAT 4 МиБ в PSRAM, копия LittleFS (включая `/tmp`), синхронизация FAT → LittleFS |
| `uart_bridge` | `vuesp USB-UART Bridge` | CDC ACM | USB CDC ↔ UART1 + авто-сброс EN/BOOT; пины — `usb.uartBridge` (по умолчанию TX17/RX18, EN4/BOOT5) |

Производитель — `vuesp`; VID:PID TinyUSB по умолчанию — `303a:0002` (проверяйте `lsusb`, номера портов `/dev/ttyACM*` и `/dev/sdX` зависят от системы и порядка подключения).

Особенности режимов:

- **CDC** (`cdc`, `composite`) — эхо: всё принятое из USB CDC отправляется обратно. На Linux появляется `/dev/ttyACM*`.
- **HID** (`hid_keyboard`, `hid_mouse`, `hid_keyboard_mouse`, `composite`) — отдельные HID keyboard/mouse интерфейсы. `usbType`/`usbKey`/`usbMouseMove`/`usbMouseClick` и `/api/usb/hid/*` работают, только если активен соответствующий HID-интерфейс и устройство перечислено; иначе возвращают `0` / HTTP `409`. HID-команды управляют **реальным ПК** — используйте осознанно, желательно на тестовой машине или в VM.
- **MSC** (`msc`, `composite`) — **RAM-диск**: 64 сектора по 512 байт = 32 КиБ, FAT12, в корне один `README.TXT` с текстом о том, что том хранится в RAM ESP32-S3. Запись на диск принимается и сохраняется в RAM до перезагрузки/переподключения.
- **MSC LittleFS** (`msc_littlefs`) — **FAT-образ 4 МиБ в PSRAM** через FatFs и кастомный diskio; подробности — в подразделе «MSC LittleFS (FAT в PSRAM)».
- **UART bridge** (`uart_bridge`) — двусторонний проброс USB CDC ACM ↔ UART1 с управлением EN/BOOT; подробности — в подразделе «UART-мост (USB CDC ↔ UART1)».
- **Vendor** (`vendor`) — vendor-specific интерфейс (class `0xFF`) с bulk echo; включены `USB.webUSB(true)` и URL `https://vuesp.ru/`. TTY-драйвера нет: проверять через WebUSB (Chrome/Chromium с HTTPS или `http://localhost`) либо libusb/PyUSB. Manufacturer — `vuesp`, product — `vuesp USB Vendor`.

### MSC LittleFS (FAT в PSRAM)

Режим `msc_littlefs` (id `8`, после `composite`, product `vuesp USB MSC LittleFS`) даёт доступ к файлам LittleFS как к обычному USB-накопителю:

- **Образ и копирование при старте.** В PSRAM выделяется 4 МиБ (`8192 × 512` байт, `MALLOC_CAP_SPIRAM`), форматируется FatFs (`FM_FAT`) и регистрируется кастомный diskio. При входе в режим содержимое LittleFS копируется в FAT целиком, **включая `/tmp`** (например `/tmp/config.bin`). Хост видит 4-МБ накопитель с FAT-разделом (`sda1`).
- **Синхронизация FAT → LittleFS** запускается:
  - при `START/STOP` stop/eject от хоста — отложенно через `loop` (`usbMscLittlefsOnStartStop()` только ставит запрос, когда `start == false`);
  - вручную — `POST /api/usb/msc/sync` или кнопкой «Синхронизировать LittleFS» на странице `/device/usb/`;
  - перед сменой режима/перезагрузкой — в `handleRestart()`, если текущий режим `msc_littlefs`.
- **Что делает синхронизация.** Создаёт и обновляет файлы и каталоги в LittleFS по FAT (с проверкой размера/содержания, чтобы не переписывать совпадающие файлы) и **удаляет в LittleFS элементы, отсутствующие в FAT**. Синхронизация выполняется под мьютексом образа.
- **Ограничения:**
  - FAT нечувствителен к регистру, LittleFS — чувствителен: имена, отличающиеся только регистром, могут не совпасть;
  - удаление файлов и каталогов (например `/www` или `/tmp/config.bin`) на ПК при синхронизации удалит их в LittleFS;
  - синхронизация во время активной записи с ПК может кратковременно блокировать USB-колбэки;
  - без PSRAM или при ошибке FatFs (`f_mkfs`/`f_mount`) диск не монтируется (medium не публикуется);
  - автоматическая синхронизация при обычном unmount зависит от того, отправляет ли ОС `START/STOP`; надёжнее нажать кнопку синхронизации или сменить режим/перезагрузить устройство.

### UART-мост (USB CDC ↔ UART1)

Режим `uart_bridge` (id `9`, product `vuesp USB-UART Bridge`) превращает плату в USB-UART переходник для прошивки внешних плат по UART с ПК (UART0/UART-цели, **не USB host**):

- **UART1:** TX = GPIO17 → RX цели, RX = GPIO18 ← TX цели по умолчанию; пины задаются в `vuesp.config.yaml` (`usb.uartBridge.tx`/`rx`), подставляются в `Serial1.begin(115200, SERIAL_8N1, RX, TX)`. TX/RX перекрёстно, GND общий, уровни **3.3 В**.
- **Авто-сброс:** EN = GPIO4 → EN/RESET цели, BOOT/IO0 = GPIO5 → BOOT/IO0 цели по умолчанию; пины задаются в `vuesp.config.yaml` (`usb.uartBridge.en`/`boot`). Маппинг как в esptool ClassicReset: `BOOT = DTR ? LOW : HIGH`, `EN = RTS ? LOW : HIGH`; при старте и отключении оба выхода HIGH. Для режима вызывается `usbCdc->enableReboot(false)`, чтобы DTR/RTS или 1200 bps не перезагрузили нашу ESP32-S3.
- **Скорость:** line coding USB CDC (`ARDUINO_USB_CDC_LINE_CODING_EVENT`) обновляет UART1 (baud/8N1 и параметры кадра), поддерживаются 115200/460800/921600 и другие скорости; применяется в `loopUsb`, не в USB-колбэке.
- **Данные:** в `loopUsb` буферы до 256 байт в обе стороны; увеличены буферы USB CDC RX и UART1 RX/TX (4096 байт).
- **GPIO:** пока активен `uart_bridge`, пины моста (`usb.uartBridge.tx/rx/en/boot`, по умолчанию 4, 5, 17, 18) отключены в портах Vuesp (`PORT_NONE`/`GPIO_DISABLED_ON`) и игнорируются в GPIO-операциях.
- **Пример с ПК:** `pio run -e <env> -t upload --upload-port /dev/ttyACM0` или `esptool.py --port /dev/ttyACM0 --baud 921600 write_flash ...`.
- **Ограничения:** только 3.3-В UART-цели и общий GND; нативные USB цели требуют ручного BOOT (авто-сброс по EN/BOOT не поможет); режим проверен на перечисление USB CDC ACM и отсутствие перезагрузки ESP32-S3 при DTR/RTS, но не проверялся на реальной плате-цели.

### Сохранение и переключение

- Выбранный режим хранится в `ConfigStore` (`/tmp/config.bin`) под ключом `"usb"`, версия `CONFIG_USB_VERSION = 1` (один байт). При отсутствии или некорректном значении используется `off`.
- Смена режима через страницу `/device/usb/` или `POST /api/usb/mode?mode=...` сохраняет значение и планирует перезагрузку через ~600 мс (с ожиданием сброса `ConfigStore` до 3 с). Перед перезагрузкой при активном `msc_littlefs` выполняется синхронизация FAT → LittleFS. Ответ API содержит `"reboot": true`.
- Набор USB-интерфейсов создаётся в `setupUsb()` при старте, поэтому применить новый режим без перезагрузки нельзя. UI показывает предупреждение о перезагрузке и обрыве текущего USB-соединения.
- Переключение между текущим OTG-режимом TinyUSB (`ARDUINO_USB_MODE=0`) и USB Serial/JTAG (`ARDUINO_USB_MODE=1`) выполняется только пересборкой прошивки.

### Страница `/device/usb/`

Пункт меню **USB** (`menu.usb`, иконка `plug`), компонент `vue/src/components/service/ServiceUsb.vue`. Две карточки:

- **USB OTG** — индикатор подключения и текущий режим, кнопка обновления статуса, выбор режима (`off`, `cdc`, `hid_keyboard`, `hid_mouse`, `hid_keyboard_mouse`, `msc`, `vendor`, `composite`, `msc_littlefs`, `uart_bridge`), кнопка «Применить и перезагрузить» (активна только при изменении режима), подсказка о применении после перезагрузки, предупреждение о перезагрузке, при активном `msc_littlefs` кнопка «Синхронизировать LittleFS» (`POST /api/usb/msc/sync`), при активном `uart_bridge` подсказка по пинам (по умолчанию TX17/RX18, EN4/BOOT5; см. `usb.uartBridge` в `vuesp.config.yaml`). Кнопка синхронизации не показывает success-уведомление: только индикатор занятости и ошибка «Не удалось синхронизировать LittleFS» при неудаче.
- **HID: клавиатура и мышь** — поле текста и кнопка «Отправить текст», поля `dx`/`dy` и кнопка «Двинуть мышь», кнопки левого/правого/среднего клика. Элементы включаются только если активный режим содержит HID keyboard/mouse и устройство подключено; иначе показывается «HID недоступен в текущем режиме».

### HTTP API

| Метод и путь | Параметры | Ответ / назначение |
| --- | --- | --- |
| `GET /api/usb` | — | `200` `{"mode":"off","modeId":0,"connected":false}`; `modeId` — индекс режима (`off`=0, `cdc`=1, `hid_keyboard`=2, `hid_mouse`=3, `hid_keyboard_mouse`=4, `msc`=5, `vendor`=6, `composite`=7, `msc_littlefs`=8, `uart_bridge`=9), `connected` — состояние USB-стека |
| `POST /api/usb/mode` | `mode` (имя режима) | Сохраняет режим и планирует перезагрузку; `200` `{"state":true,"mode":"...","modeId":N,"connected":...,"reboot":true}`; `400` при отсутствии/неизвестном режиме; `500` при ошибке записи |
| `POST /api/usb/msc/sync` | — | Синхронизирует FAT → LittleFS; доступно только в режиме `msc_littlefs`; `200` `{"state":true}`; `409` если активен другой режим; `500` при ошибке синхронизации |
| `POST /api/usb/hid/type` | `text` (1..256 символов) | Печатает текст через HID keyboard; `200` `{"state":true}`; `400` при пустом/слишком длинном тексте; `409` если HID не готов |
| `POST /api/usb/hid/mouse` | `dx`, `dy` (целые, −4096..4096) | Двигает HID mouse; крупные сдвиги дробятся на шаги ≤127; `200` `{"state":true}`; `400` при неверных параметрах; `409` если HID не готов |
| `POST /api/usb/hid/click` | `button` (опционально, по умолчанию 0: `0` — left, `1` — right, `2` — middle) | Клик HID mouse; `200` `{"state":true}`; `400` при неверной кнопке; `409` если HID не готов |

Примеры:

```bash
curl 'http://<device-ip>/api/usb'
curl -X POST 'http://<device-ip>/api/usb/mode?mode=hid_keyboard_mouse'
curl -X POST 'http://<device-ip>/api/usb/msc/sync'
curl -X POST 'http://<device-ip>/api/usb/hid/type?text=hello%20from%20vuesp'
curl -X POST 'http://<device-ip>/api/usb/hid/mouse?dx=20&dy=0'
curl -X POST 'http://<device-ip>/api/usb/hid/click?button=0'
```

После `POST /api/usb/mode` устройство перезагружается (~600 мс), веб-соединение прерывается; дождитесь старта и обновите страницу.

### ScriptRunner (USB HID)

Функции добавлены модулем `usb` (`config/modules/usb.yaml`), ID 16–19:

| ID | Функция | Аргументы | Возврат | Назначение |
| ---: | --- | --- | --- | --- |
| 16 | `usbType(text)` | строка (до 255 байт, `\r` пропускается) | `1`/`0` | напечатать текст через HID keyboard |
| 17 | `usbKey(code, modifier?)` | код клавиши 1..0xE7, модификаторы 0..15 (опц.) | `1`/`0` | отправить raw HID keycode; `modifier`: `1`=Ctrl, `2`=Shift, `4`=Alt, `8`=GUI |
| 18 | `usbMouseMove(dx, dy)` | целые сдвиги (шаги ≤127) | `1`/`0` | двигать HID mouse |
| 19 | `usbMouseClick(button?)` | `0`=left, `1`=right, `2`=middle (по умолчанию 0) | `1`/`0` | клик HID mouse |

- Все функции возвращают `0`, если HID-интерфейс не активен (режим без HID или USB не подключён/не готов).
- Неверный диапазон `code`/`modifiers`/`button` или неверный тип аргумента — ошибка времени выполнения скрипта (`return false`).
- `usbType` отправляет каждый символ с паузой 10 мс и отпускает клавиши в конце; `usbKey` отправляет отчёт, паузу 10 мс, release, ещё 10 мс; `usbMouseMove` дробит сдвиг на шаги до ±127 с паузой 10 мс.
- HID работает в режимах `hid_keyboard`, `hid_mouse`, `hid_keyboard_mouse` и `composite`; перед запуском скрипта выберите режим и перезагрузите устройство.

Пример `config/modules/usb/examples/usb_demo.js`:

```js
// USB OTG HID demo. Select a HID or composite USB mode and reboot first.
usbType('hello from vuesp\n');
usbMouseMove(20, 0);
usbMouseClick(0);
```

### Сборка и флаги

`platformio.ini` переведён на OTG:

```ini
build_unflags =
	-DARDUINO_USB_MODE=1
build_flags =
	...
	-D ARDUINO_USB_MODE=0
	-D ARDUINO_USB_CDC_ON_BOOT=0
	-D ARDUINO_USB_MSC_ON_BOOT=0
	-D ARDUINO_USB_DFU_ON_BOOT=0
```

- `build_unflags = -DARDUINO_USB_MODE=1` убирает флаг, который board `esp32-s3-devkitc-1` добавляет по умолчанию.
- `ARDUINO_USB_MODE=0` включает TinyUSB device-стек (`USB.h`, `USBCDC`, `USBHID`, `USBMSC`, `USBVendor`).
- `ARDUINO_USB_CDC_ON_BOOT=0` оставляет `Serial` на UART0 (USB-UART мост), а нативный USB отдаётся TinyUSB.
- `ARDUINO_USB_MSC_ON_BOOT=0` и `ARDUINO_USB_DFU_ON_BOOT=0` отключают автоматические MSC/DFU-интерфейсы на старте, чтобы интерфейсы создавались только выбранным режимом.

Прошивка и монитор — через USB-UART мост (UART0, `/dev/ttyACM1`):

```bash
pio run -e esp32-s3
pio run -e esp32-s3 -t upload --upload-port /dev/ttyACM1
pio device monitor -e esp32-s3 -p /dev/ttyACM1
```

### Учебные примеры `examples/usb-otg/`

Отдельный PlatformIO-проект `examples/usb-otg/` с минимальными примерами TinyUSB (описание и проверка на ПК — в `examples/usb-otg/README.md`). В основную сборку и CI не входит.

| env | Что делает | Интерфейсы нативного USB |
| --- | --- | --- |
| `cdc_echo` | эхо UART ↔ USB CDC | CDC |
| `hid_keyboard` | BOOT/`t` печатает тестовую строку | HID keyboard |
| `hid_mouse` | BOOT/`t`/`m` двигает курсор и кликает | HID mouse |
| `msc_ramdisk` | FAT12 RAM-диск 32 КиБ с `README.TXT` | Mass Storage |
| `vendor_webusb` | Vendor bulk echo + WebUSB | Vendor (class 255) |
| `composite_cdc_hid_msc` | CDC + HID keyboard + MSC | CDC + HID + MSC |

```bash
pio run -d examples/usb-otg
pio run -d examples/usb-otg -e cdc_echo
pio run -d examples/usb-otg -e cdc_echo -t upload --upload-port /dev/ttyACM1
```

Примеры проверены на плате, включая MSC RAM-диск и composite. Заливка примера заменяет приложение Vuesp во flash; вернуть основную прошивку — прошить корневой проект через USB-UART. Примеры не участвуют в основной сборке и CI.

## Распиновка

### Свободные GPIO

По умолчанию (RGB на GPIO48) в `ports[]` (`src/gpio/gpio.cpp`) и на dashboard 24 порта:

`1, 2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 21, 38, 39, 40, 41, 42, 47`

| GPIO | Режим по умолчанию | Примечание |
| --- | --- | --- |
| 1, 2, 4–18 | `PORT_INPUT` | поддерживают ADC (`PORT_ALL_NOT_DAC`) |
| 21 | `PORT_INPUT` | без ADC (`PORT_ALL_NOT_DAC_AND_ADC`) |
| 38–42, 47 | `PORT_INPUT` | без ADC (`PORT_ALL_NOT_DAC_AND_ADC`) |
| 48 | — | занят встроенным WS2812 по умолчанию; без ADC |

- Все порты по умолчанию: режим `PORT_INPUT`, прерывания выключены (`GPIO_INTERRUPT_OFF`), отключение выключено (`GPIO_DISABLED_OFF`).
- GPIO 1–18 помечены в прошивке как ADC-совместимые; GPIO3 в порты не входит (strapping), поэтому из свободных ADC-пинов доступны 1, 2 и 4–18.
- Встроенного DAC на ESP32-S3 нет.
- На странице `/device/gpio/` можно включить режимы входа, входа с подтяжкой, выхода, открытого стока, ШИМ, ADC и OneWire; кнопки dashboard управляют выходом после переключения пина в режим выхода/ШИМ (или пин используется как вход-кнопка с включённым «Кнопка»).
- При `VUESP_RGB_GPIO=38` в таблицу добавляется GPIO48 и исключается GPIO38: свободными становятся `..., 21, 39, 40, 41, 42, 47, 48`.

### Занятые и служебные выводы

Не выводятся в пользовательские порты и недоступны как GPIO:

| GPIO | Назначение |
| --- | --- |
| 19, 20 | USB (нативный USB OTG/TinyUSB, D-/D+) |
| 22–37 | линии flash/PSRAM модуля; у N16R8 Octal SPI PSRAM занимает 33–37 |
| 43, 44 | UART0 (TX/RX), подключены к USB-UART мосту |
| 0, 3, 45, 46 | strapping-пины |
| 48 (по умолчанию) / 38 (v1.1) | встроенный WS2812 (`VUESP_RGB_GPIO`) |

GPIO 22–25 на модулях ESP32-S3-WROOM-1 не выведены, 26–32 заняты flash, 33–37 — Octal PSRAM. Линии flash/PSRAM не использовать для внешних подключений.

### Смена пина WS2812

1. В `platformio.ini` поменяйте `-D VUESP_RGB_GPIO=48` на `-D VUESP_RGB_GPIO=38` (или наоборот).
2. Пересоберите прошивку: таблица `ports[]` автоматически исключит новый занятый пин и освободит старый.
3. Вручную поправьте `vue/json/dashboard.json`: удалите плитку нового занятого пина и добавьте плитку освободившегося. Сейчас в `dashboard.json` есть `ports.38` и нет `ports.48`; для светодиода на GPIO38 нужно удалить `ports.38` и добавить `ports.48`.
4. Пересоберите web (`npm run build-web`) и прошейте прошивку и LittleFS. Если ранее сохранялись настройки GPIO, проверьте их на странице `/device/gpio/`.

## Встроенный WS2812

### Драйвер

`src/leds/leds.cpp` управляет одним светодиодом WS2812 через RMT-канал 0. Тайминги рассчитаны на 40 МГц (делитель 2 от 80 МГц APB, тик 25 нс): T0H 16, T0L 32, T1H 32, T1L 16, сброс 2400 тиков (~60 мкс). Порядок байтов — GRB:

```cpp
const uint8_t bytes[3] = {g, r, b};
```

Если цвета перепутаны, проверьте тип светодиода/распайку и поменяйте порядок байтов в `sendLed()`. При старте светодиод инициализируется тёмным, затем в `setupDelay()` применяется сохранённый цвет `ledsApplyColor(device.rgb)`.

Разбор цвета (`src/leds/color.cpp`): принимаются `#RRGGBB`, `RRGGBB`, `off` (и `OFF`/`Off`) и пустая строка (выключено). Некорректная строка трактуется как выключение и пишется в лог. В `Device.rgb` и на dashboard чёрный цвет хранится как пустая строка `""`, иначе — `#RRGGBB` в верхнем регистре.

### Dashboard

Палитра `rgb.led` в `vue/json/dashboard.json`:

- `args`: `["device.rgb", "device"]`;
- `set`: `{ ...b, command: CMD.SET, rgb: v }`;
- пустое значение соответствует выключенному светодиоду.

На dashboard также выведены плитки-кнопки для всех свободных портов `ports.N` (24 плитки при RGB на GPIO48).

### Протокол, DataSchema и ConfigStore

Структура `Device` (`src/const/protocol.h`, упакована `#pragma pack`):

| Поле | Тип | Назначение |
| --- | --- | --- |
| `key` | `uint8_t` | ключ `KEY_DEVICE` |
| `command` | `uint8_t` | `CMD_SET` — применить `rgb` и запросить сохранение; `CMD_SAVE` — сохранить сразу |
| `analog` | `uint16_t` | штатное поле Vuesp |
| `now` | `uint32_t` | штатное поле Vuesp |
| `list` | `uint32_t` | штатное поле Vuesp |
| `message` | `char[32]` | штатное поле Vuesp |
| `rgb` | `char[8]` | цвет WS2812: `"#RRGGBB"` или `""` |

Поведение (`src/device/device.cpp`):

- по `CMD_SET` вызывается `ledsApplyColor(device.rgb)`, затем `Device.rgb` синхронизируется с фактическим состоянием LED и запускается сохранение в `ConfigStore` (не чаще раза в 500 мс; при нехватке места — `flush()` и повтор);
- по `CMD_SAVE` запись выполняется сразу;
- на прочих командах прошивка не даёт устаревшему UI перезаписать цвет: поле `rgb` синхронизируется из текущего состояния LED перед отправкой;
- при загрузке `setupFirstDevice()` читает ключ `"device"` с версией `CONFIG_DEVICE_VERSION = 2` (версия поднята из-за поля `rgb`), затем применяется сохранённый цвет;
- `CONFIG_PORTS_VERSION = 1`, `CONFIG_USB_VERSION = 1`, хранилище — `/tmp/config.bin`, формат `CONFIG_STORE_FORMAT_VERSION = 1`.

`src/data/DataSchema.h` экспортирует скриптам:

| Данные | Поле | Доступ |
| --- | --- | --- |
| `device` | `analog` | `DATA_RW` |
| `device` | `now` | `DATA_R` |
| `device` | `list` | `DATA_RW` |
| `device` | `message` | `DATA_RW` |
| `device` | `rgb` | `DATA_R` (только чтение) |
| `info` | `date` | `DATA_RW` |
| `info` | остальные поля (`firmware`, `totalBytes`, `usedBytes`, `id`, `uptime`, `name`, `board`, `freeHeap`, `minFreeHeap`, `maxBlock`, `stackFree`, `loopLastUs`, `loopMaxUs`, `loopP95Us`, `loopCount`, `fragmentation`, `clients`, `scripts`, `peers`, `wifi`, `diagnostics`) | `DATA_R` |

Изменить цвет из скрипта можно только функцией `rgb()`; чтение — `$device.rgb`. USB OTG-режим в `Device` не входит и через WebSocket не передаётся — он управляется через `/api/usb*`.

### ScriptRunner

Функция `rgb` (id `6`, аргументов 1..3, возврат `int`):

```js
rgb('#28b7f0');     // цвет строкой
rgb('28b7f0');      // без #
rgb(40, 183, 240);  // R, G, B
rgb('');            // выключить
rgb('off');         // выключить
```

- При одном аргументе требуется строка; при трёх — числа (`int`/`uint`/`float`), значения ограничиваются диапазоном 0..255.
- Успешный вызов возвращает `1` (`VAL_INT`).
- Неверное число аргументов или неподходящий тип — ошибка времени выполнения (`return false`).
- Некорректная hex-строка не является ошибкой скрипта: светодиод выключается, в лог пишется `[leds] invalid color`.

## ScriptRunner

Прошивка использует байткод-движок VBC1: скрипты создаются в студии `/script/`, компилируются в браузере и сохраняются в `/www/scripts.bc`.

### Функции

| ID | Функция | Аргументы | Назначение |
| ---: | --- | --- | --- |
| 1 | `fade(gpio, value, time)` | gpio, целевое значение, время | плавно изменить выход (ШИМ) |
| 2 | `udp(peer, value)` | id получателя, значение | отправить UDP-пакет |
| 6 | `rgb(color)` / `rgb(r, g, b)` | цвет строкой или R/G/B 0..255; пустая строка или `off` — выключить | встроенный WS2812 |
| 8 | `udpData(type)` | тип данных | данные последнего UDP-пакета |
| 14 | `ds(id)` | 16-hex адрес или индекс | температура Dallas/OneWire (порт в режиме OneWire) |
| 15 | `dsCount()` | — | число найденных датчиков Dallas |
| 16 | `usbType(text)` | строка (до 255 байт) | HID keyboard: напечатать текст |
| 17 | `usbKey(code, modifier?)` | код 1..0xE7, модификаторы 0..15 | HID keyboard: raw keycode (`1`=Ctrl, `2`=Shift, `4`=Alt, `8`=GUI) |
| 18 | `usbMouseMove(dx, dy)` | сдвиги по X/Y | HID mouse: движение |
| 19 | `usbMouseClick(button?)` | `0`=left, `1`=right, `2`=middle | HID mouse: клик |

USB-функции возвращают `0`, если HID-интерфейс не активен; подробности — в разделе «USB OTG (device) → ScriptRunner (USB HID)».

### События

| ID | Событие | Аргументы | Назначение |
| ---: | --- | --- | --- |
| 1 | `btn` | `gpio`, `value` | изменение входа-кнопки |
| 2 | `btn_c` | `gpio`, `value`, `count` | клик |
| 3 | `btn_l` | `gpio`, `value` | длинное нажатие |
| 4 | `btn_r` | `gpio`, `value` | повтор при удержании |
| 6 | `time` | `hours`, `minutes` | часы/минуты аптайма |
| 10 | `udp` | `peer`, `type`, `size` | входящий UDP-пакет |

Лимиты VM и список функций/событий заданы в `vuesp.config.yaml` и модулях `config/modules/*.yaml` (`usb.yaml`), генерируются в `src/generated/scriptManifest.h` и `vue/src/generated/scriptManifest.ts`; их же отдаёт `GET /api/vm/capabilities`. Максимум шин OneWire — 2 (`hardware.oneWireBuses`). Подсказки редактора — `vue/json/suggestions.json` (функции `rgb`, `udp`, `udpData`, `ds`, `dsCount`, `usbType`, `usbKey`, `usbMouseMove`, `usbMouseClick`).

### Dashboard и скрипты по умолчанию

`vue/json/dashboard.json` содержит:

- `rgb.led` — палитра встроенного WS2812;
- `ports.1`, `ports.2`, `ports.4`–`ports.18`, `ports.21`, `ports.38`–`ports.42`, `ports.47` — кнопки GPIO (24 плитки).

`web.dashboard.cards` в `vuesp.config.yaml`: `button`, `palette`, `chart`. Тип `chart` оставлен для совместимости типизации шаблонной страницы dashboard, в `dashboard.json` карточек chart нет.

Примеры в `scripts/defaults/*.js` и `config/modules/usb/examples/`:

| Скрипт | Что делает |
| --- | --- |
| `boot` | пишет `boot` в лог и вызывает `gpio_events` |
| `rgb_demo` | включает `#28b7f0` на 1 с, затем выключает `rgb('')` |
| `gpio_demo` | мигает GPIO4 три раза через `$p4` (порт должен быть выходом/ШИМ) |
| `gpio_events` | обработчики `btn_c` / `btn_l` переключают `$p4`, `btn_r` пишет в лог |
| `usb_demo` | HID-демо: `usbType('hello from vuesp\n')`, `usbMouseMove(20, 0)`, `usbMouseClick(0)` (нужен HID/composite-режим после перезагрузки) |

Пакет скриптов собирается `npm run default-scripts` в `src/generated/defaultScripts.h`; прошивка записывает его в `/www/scripts.bc` только если на устройстве ещё нет пакета и резервной копии (`.bak`), поэтому обновление прошивки не затирает пользовательские скрипты.

## Web UI и HTTP API

Страницы:

- `/` — главная;
- `/dashboard/` — панель с палитрой RGB и плитками GPIO;
- `/script/` — студия ScriptRunner;
- `/device/settings/` — Wi-Fi, авторизация, система;
- `/device/gpio/` — настройка свободных портов и служебный список;
- `/device/storage/` — файловый менеджер LittleFS;
- `/device/usb/` — USB OTG: статус, выбор режима, синхронизация MSC LittleFS, HID-демо;
- `/recovery` — страница восстановления.

Меню: Главная, Панель, Сценарии, Настройки, Файловая система, GPIO, USB. Локали: `ru`, `en`.

HTTP API и WebSocket:

- `/` — web UI и статика из `/www`;
- `/api/fs` — браузер/загрузка/удаление файлов LittleFS;
- `/api/copy` — копирование файлов;
- `/api/update` — OTA-обновление прошивки и файловой системы;
- `/api/vm/bytecode`, `/api/vm/capabilities`, `/api/vm/list` — HTTP API байткод-раннера;
- `/api/usb`, `/api/usb/mode`, `/api/usb/msc/sync`, `/api/usb/hid/type`, `/api/usb/hid/mouse`, `/api/usb/hid/click` — USB OTG: статус, смена режима, синхронизация FAT → LittleFS, HID keyboard/mouse (см. раздел «USB OTG (device) → HTTP API»);
- `/esp` — WebSocket с бинарным протоколом состояния и команд (`KEY_DEVICE`, `KEY_PORT`, `KEY_SETTINGS` и др.).

Модулей Modbus, Serial-консоли UART2, Ethernet и SD в сборке нет; SD- и Modbus-страницы не используются.

## Сборка и прошивка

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

Если менялись `vuesp.config.yaml`, `protocol.h`, `DataSchema.h`, `scripts/defaults/*.js` или `config/modules/*/examples/`, перегенерируйте файлы (`npm run scripts` или отдельные `config`, `manifest`, `protocol`, `data-schema`, `default-scripts`) до `build-web`.

Прошивка и файловая система из корня проекта:

```bash
cd ..
pio run -e esp32-s3
pio run -e esp32-s3 -t buildfs
```

`build/esp32-s3/firmware.bin` — прошивка, `build/esp32-s3/littlefs.bin` — образ LittleFS из `data/` (Vite собирает web в `data/www`).

Заливка и монитор по USB:

```bash
pio run -e esp32-s3 -t upload --upload-port /dev/ttyACM1
pio run -e esp32-s3 -t uploadfs --upload-port /dev/ttyACM1
pio device monitor -e esp32-s3 -p /dev/ttyACM1
```

Порт можно не указывать — PlatformIO выберет его автоматически. В текущей конфигурации `Serial` — это UART0/USB-UART мост QinHeng `1a86:55d3` (при проверке `/dev/ttyACM1`); нативный Type-C занят TinyUSB device и не является `Serial` для заливки/монитора. Скорость монитора 115200, заливки 921600.

`uploadfs` заменяет файловую систему целиком и стирает `/tmp/config.bin` (включая USB-режим) и пользовательские скрипты `/www/scripts.bc`.

## Ограничения

- **MSC RAM-диск (`msc`)**: 32 КБ FAT12, один `README.TXT`; запись живёт до перезагрузки/переподключения.
- **MSC LittleFS (`msc_littlefs`)**: FAT-образ 4 МиБ хранится в PSRAM (нужна PSRAM; без неё или при ошибке FatFs диск не монтируется). FAT нечувствителен к регистру, LittleFS — чувствителен; удаление файлов и каталогов (например `/www` или `/tmp/config.bin`) на ПК удалит их и из LittleFS при синхронизации. Синхронизация во время активной записи с ПК может кратковременно блокировать USB-колбэки. Автоматическая синхронизация при обычном unmount зависит от отправки ОС `START/STOP` — надёжнее кнопка «Синхронизировать LittleFS» или смена режима/перезагрузка.
- **UART-мост (`uart_bridge`)**: только UART-цели с логикой 3.3 В и общим GND (не 5 В и не USB host); авто-сброс по DTR/RTS работает через EN/BOOT и не помогает нативным USB-целям (там BOOT замыкают вручную); скорость UART1 следует line coding USB CDC; пины моста (`usb.uartBridge.tx/rx/en/boot`, по умолчанию 4, 5, 17, 18) временно отключены в портах Vuesp; режим проверен на перечисление USB CDC ACM и отсутствие перезагрузки ESP32-S3 при DTR/RTS, но не проверялся на реальной плате-цели.
- **USB host не реализован**: подключение USB-устройств к ESP32-S3 не поддерживается; для будущего host-режима понадобятся отдельный стек (ESP-IDF USB Host / TinyUSB host) и внешний VBUS 5 В через OTG-переходник (ESP32-S3 не выдаёт питание на VBUS сам).
- **Переключение USB Serial/JTAG ↔ OTG только пересборкой**: текущая сборка использует `ARDUINO_USB_MODE=0`; чтобы вернуть нативный USB Serial/JTAG (`ARDUINO_USB_MODE=1`, `ARDUINO_USB_CDC_ON_BOOT=1`), нужно править `platformio.ini` и пересобирать прошивку. Смена USB OTG-режима между `off/cdc/hid_*/msc/vendor/composite/msc_littlefs/uart_bridge` делается через веб/API с перезагрузкой (~600 мс).
- **Composite занимает почти все endpoints** ESP32-S3. Если на другой версии Arduino core интерфейсы не перечисляются, смотрите лог `Serial` на ошибки выделения endpoints (`No available duplex endpoints`) и сокращайте комбинацию.
- **HID управляет реальным ПК**: `usbType`, `usbKey`, `usbMouseMove`, `usbMouseClick`, `/api/usb/hid/*`, `usb_demo.js` и примеры `examples/usb-otg/` отправляют настоящие HID-события. Используйте осознанно и лучше на тестовой машине/VM; в режиме без HID функции возвращают `0`, API — `409`.
- **Vendor без tty**: интерфейс class `0xFF` не создаёт `/dev/ttyACM*`; проверка через WebUSB (HTTPS или `http://localhost`) или libusb/PyUSB (на Linux может нужен udev-правило/root).
- **Проверка на железе**: прошивка прошита; проверены USB OTG-режимы — CDC echo, переключение режимов, перечисление HID keyboard/mouse и API, MSC RAM-диск, vendor, composite (CDC echo, MSC `README.TXT`, интерфейсы); HID-печать и движение подтверждены через API (`state: true`). Для `msc_littlefs` проверены перечисление режима, монтирование `sda1` 4 МБ FAT, видимость `/www` и `/tmp/config.bin`; запись файла с ПК, ручная синхронизация и синхронизация перед сменой режима — файл появляется в LittleFS (`/api/fs?file=...`). `uart_bridge` проверен на перечисление USB CDC ACM и отсутствие перезагрузки ESP32-S3 при DTR/RTS, но не проверялся на реальной плате-цели. Не проверялись на железе: GPIO, WS2812 (пин и порядок цветов), OTA и WebSocket.
- **Нет microSD**: `features.storage: false`, `storage.sd.enabled: false`; используется только LittleFS (`storage.fs: true`).
- **Нет Modbus, Serial-консоли UART2 и Ethernet**: `features.modbus`, `features.serial`, `features.ethernet` — `false`; Ethernet на ESP32-S3 в прошивке не поддерживается (при включении генерация/сборка выдаёт ошибку). `Serial` при этом идёт в UART0/USB-UART мост.
- **Нет DAC**: ESP32-S3 не имеет встроенного DAC; режим DAC в портах не используется.
- **WS2812 зависит от ревизии**: пин по умолчанию GPIO48, на v1.1 — GPIO38; порядок цветов GRB проверять на конкретной плате. Некорректная строка цвета выключает светодиод.
- **ADC**: в таблице портов ADC помечен у GPIO 1–18 (из свободных доступны 1, 2, 4–18); остальные свободные GPIO — без ADC.
- **`uploadfs`** пересоздаёт LittleFS и стирает `/tmp/config.bin` и `/www/scripts.bc`; для обновления по сети используйте `/api/update` и `/api/fs`.

## Файлы проекта

- `vuesp.config.yaml` — единый источник настроек: `board: esp32-s3`, `firmwareVersion: 6.10.0`, фичи (`script`, `discovery`, `dashboard`, `storage: false`, `usb: true`), `usb.uartBridge` (пины UART-моста), `storage.fs: true`, сеть, лимиты VM, функции/события ScriptRunner, меню (включая USB) и карточки dashboard.
- `config/modules/usb.yaml` — модуль USB OTG: `src/usb`, страница `/device/usb/`, локали `usb`, функции ScriptRunner 16–19.
- `platformio.ini` — env `esp32-s3` (N16R8, PSRAM opi, `default_16MB.csv`, flash_mode dio, OTG-флаги TinyUSB, `VUESP_RGB_GPIO=48`, зависимости).
- `src/usb/usb.cpp`, `src/usb/usb.h` — TinyUSB device-режимы, RAM-диск FAT12, CDC/Vendor echo, HID-обработчики и скриптовые функции, сохранение режима и отложенная перезагрузка.
- `src/usb/usb_msc_littlefs.cpp`, `src/usb/usb_msc_littlefs.h` — MSC поверх LittleFS: 4 МиБ FAT-образ в PSRAM (FatFs + кастомный diskio), копирование LittleFS → FAT целиком (включая `/tmp`), синхронизация FAT → LittleFS, обработка `START/STOP`.
- `src/usb/usb_uart_bridge.cpp`, `src/usb/usb_uart_bridge.h` — UART-мост USB CDC ACM ↔ UART1, line coding → baud, авто-сброс по DTR/RTS; пины берутся из `usb.uartBridge` (по умолчанию TX17/RX18, EN4/BOOT5).
- `src/usb/usb_http.cpp` — HTTP API `/api/usb*` (включая `POST /api/usb/msc/sync`).
- `vue/src/components/service/ServiceUsb.vue` — страница `/device/usb/`.
- `config/modules/usb/examples/usb_demo.js` — пример HID-скрипта (модуль USB).
- `examples/usb-otg/` — отдельный учебный PlatformIO-проект TinyUSB (CDC/HID/MSC/Vendor/Composite), не входит в основную сборку и CI.
- `src/leds/leds.cpp`, `src/leds/color.cpp` — WS2812 через RMT, разбор/формат hex-цвета, обработчик `rgb`.
- `src/device/device.cpp` — структура `Device`, `CMD_SET`/`CMD_SAVE`, синхронизация `rgb`, сохранение в `ConfigStore`.
- `src/gpio/gpio.cpp` — таблица 24 свободных портов, исключение служебных пинов и пина RGB.
- `src/const/protocol.h` — протокол и `Device`; `src/data/DataSchema.h` — поля данных для скриптов; `src/config/ConfigStore.h` — версии `CONFIG_DEVICE_VERSION=2`, `CONFIG_PORTS_VERSION=1`, `CONFIG_USB_VERSION=1`.
- `src/runner/bytecode/` — байткод-раннер VBC1 и `/api/vm/*`.
- `src/generated/*`, `vue/src/generated/*` — сгенерированные конфиг, манифест, схема данных, протокол и дефолтные скрипты.
- `vue/json/dashboard.json`, `vue/json/suggestions.json`, `vue/json/locales/*`, `vue/json/menu.json` — dashboard, подсказки, локали и меню.
- `scripts/defaults/*.js` — примеры скриптов (`boot`, `rgb_demo`, `gpio_demo`, `gpio_events`); `usb_demo` — в `config/modules/usb/examples/`.
- `src/tests/` — host-тесты, включая `test_leds` (разбор/формат RGB) и тесты ScriptRunner/данных.
- `data/` — образ LittleFS (`data/www` собирается Vite).

## Публикация, версии и лицензия

- Репозиторий: <https://github.com/bondrogeen/vuesp.s3-n16r8>
- Релизы: <https://github.com/bondrogeen/vuesp.s3-n16r8/releases>
- Метаданные каталога: `vuesp.json`; контент: `vuesp.content.json`; изображения: `github/images/logo.webp`, `github/images/cover.webp`, `github/images/screen/*.webp`
- Версии: прошивка 6.10.0, web UI 6.10.0, `vuesp-components@6.6.0`
- Лицензия: MIT

## Источники

- [ESP32-S3-DevKitC-1 v1.1 User Guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html)
- [ESP32-S3-DevKitC-1 v1.0 User Guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.0.html)
- [ESP32-S3-DevKitC-1 Documentation](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/index.html)
- [ESP32-S3-WROOM-1/WROOM-1U Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf)
- [ESP32-S3 Datasheet](https://www.espressif.com/sites/default/files/documentation/esp32-s3_datasheet_en.pdf)
- [ESP-IDF — USB Serial/JTAG Console](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/api-guides/usb-serial-jtag-console.html)
- [WCH CH343](https://www.wch-ic.com/products/CH343.html)
- [TinyUSB](https://github.com/hathach/tinyusb)
- [WebUSB API (MDN)](https://developer.mozilla.org/en-US/docs/Web/API/USB)
- [Vuesp](https://github.com/bondrogeen/vuesp)
- [Документация Vuesp](https://docs.vuesp.ru)
