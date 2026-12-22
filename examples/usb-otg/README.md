# Учебные примеры USB OTG (device) для ESP32-S3 N16R8

Набор минимальных примеров работы ESP32-S3 в **device-режиме** через TinyUSB:
CDC, HID, Mass Storage, Vendor/WebUSB и их composite-объединение.
Host-режим (подключение USB-устройств к ESP32-S3) здесь не рассматривается:
в Arduino core 2.0.17 для ESP32-S3 нет библиотеки `USBHost`.

> Примеры живут отдельным PlatformIO-проектом в `examples/usb-otg/`.
> Они **не входят** в основную сборку Vuesp (`src/`, корневой `platformio.ini`) и не запускаются в CI.

## Плата и два Type-C

На плате два разъёма Type-C:

- **USB-UART** — через мост QinHeng `1a86:55d3`, подключён к UART0 ESP32-S3.
  В Linux обычно виден как `/dev/ttyACM1` (может отличаться при другой нумерации).
  Через него идёт прошивка, `Serial` и консольный вывод примеров.
- **Native USB** — напрямую к GPIO19/20 ESP32-S3. В примерах на нём поднимается
  TinyUSB-устройство: `USBCDC`, `USBHID`, `USBMSC` или `USBVendor`.

Оба разъёма можно подключить к ПК одновременно: UART-мост даёт логи и загрузку,
нативный USB — само USB-устройство. Если плата не стартует от одного разъёма,
проверьте питание и подключите UART-мост.

## Зачем `ARDUINO_USB_MODE=0`

Основная прошивка Vuesp также переведена на OTG и использует те же флаги:
`ARDUINO_USB_MODE=0`, `ARDUINO_USB_CDC_ON_BOOT=0`, `ARDUINO_USB_MSC_ON_BOOT=0`,
`ARDUINO_USB_DFU_ON_BOOT=0`; `Serial` идёт в UART0/USB-UART мост. Ранее
использовались `ARDUINO_USB_MODE=1` и `ARDUINO_USB_CDC_ON_BOOT=1` (`Serial` —
встроенный USB CDC, TinyUSB device-стек не задействован). Для TinyUSB-примеров
нужен режим OTG:

```ini
-D ARDUINO_USB_MODE=0
-D ARDUINO_USB_CDC_ON_BOOT=0
-D ARDUINO_USB_MSC_ON_BOOT=0
-D ARDUINO_USB_DFU_ON_BOOT=0
```

- `ARDUINO_USB_MODE=0` включает TinyUSB в device-режиме (появляются `USB.h`,
  `USBCDC`, `USBHID`, `USBMSC`, `USBVendor`).
- `ARDUINO_USB_CDC_ON_BOOT=0` оставляет `Serial` на UART0 (мосту), а `USBSerial`
  создаётся вручную как `USBCDC` на нативном USB.
- `ARDUINO_USB_MSC_ON_BOOT=0` и `ARDUINO_USB_DFU_ON_BOOT=0` отключают
  автоматические MSC/DFU-интерфейсы на старте, чтобы порт и интерфейсы
  создавались только примером.

В `platformio.ini` также стоит `build_unflags = -DARDUINO_USB_MODE=1`, потому что
board `esp32-s3-devkitc-1` по умолчанию добавляет `-DARDUINO_USB_MODE=1`.

## Сборка и прошивка

Из корня проекта:

```bash
pio run -d examples/usb-otg
pio run -d examples/usb-otg -e cdc_echo
pio run -d examples/usb-otg -e cdc_echo -t upload --upload-port /dev/ttyACM1
```

Или из `examples/usb-otg/`:

```bash
cd examples/usb-otg
pio run
pio run -e hid_keyboard
pio run -e hid_keyboard -t upload --upload-port /dev/ttyACM1
pio device monitor -p /dev/ttyACM1 -b 115200
```

Все env:

| env | Что делает | Интерфейсы нативного USB |
| --- | --- | --- |
| `cdc_echo` | события USB/CDC, эхо UART ↔ USB CDC | CDC (один `/dev/ttyACM*`) |
| `hid_keyboard` | BOOT/`t` → печатает тестовую строку | HID keyboard |
| `hid_mouse` | BOOT/`t`/`m` → курсор по квадрату + ЛКМ | HID mouse |
| `msc_ramdisk` | FAT12 RAM-диск 32 КиБ с `README.TXT` | Mass Storage (`/dev/sdX`) |
| `vendor_webusb` | Vendor bulk echo + имена/WebUSB | Vendor (class 255), WebUSB |
| `composite_cdc_hid_msc` | CDC + HID keyboard + MSC в одном устройстве | CDC + HID + MSC |

В примерах заданы строки производителя/продукта `vuesp` и `vuesp USB ...`.
VID:PID по умолчанию из core 2.0.17 — `303a:0002`.

BOOT-кнопка на ESP32-S3 — это GPIO0 (вход с `INPUT_PULLUP`). **Не держите её
при включении/сбросе** — иначе плата уйдёт в ROM download mode. Нажимайте коротко
уже после загрузки.

## Проверка на ПК

### Общие команды

```bash
lsusb | grep -E '1a86:55d3|303a:'
ls /dev/ttyACM*
ls -l /dev/serial/by-id/
dmesg | tail -30
```

Мост QinHeng остаётся `1a86:55d3` и `/dev/ttyACM1`. Нативное USB-устройство
ESP32-S3 — `303a:0002` с новым `/dev/ttyACM*` (CDC) или `/dev/sdX` (MSC).
Номера портов зависят от порядка подключения — ориентируйтесь на `lsusb`,
`/dev/serial/by-id/` и `dmesg`.

### `cdc_echo`

1. Прошейте `cdc_echo` и откройте UART-лог на `/dev/ttyACM1`.
2. Найдите новый нативный CDC-порт (`ls /dev/ttyACM*`) и откройте его терминалом.
3. В терминале нативного порта введите текст — он должен эхом вернуться.
   В UART-логе появятся события `[USB] PLUGGED`, `[CDC] CONNECTED`,
   `[CDC] LINE STATE ...`, `[CDC] RX ...`.
4. Текст, введённый в UART-мост, отправляется в USB CDC.

### `hid_keyboard`

1. Прошейте, откройте на ПК текстовый редактор (Caps Lock выключен, раскладка
   желательно US — HID отправляет US-скан-коды).
2. Коротко нажмите BOOT или отправьте `t` в UART-монитор `/dev/ttyACM1`.
3. В активное окно напечатается `hello from vuesp usb-otg` и Enter.
4. В UART-логе видны `[HID] typing`, статус LED и события USB.

### `hid_mouse`

1. Убедитесь, что можете управлять мышью на ПК (лучше тестовая машина/VM).
2. Нажмите BOOT или отправьте `t`/`m` в UART-монитор.
3. Курсор сдвинется по квадрату 40×40 px и выполнит левый клик.
4. Перед движением проверяется `HID.ready()`.

### `msc_ramdisk`

1. После прошивки и подключения нативного USB в `dmesg` появится новое
   блочное устройство, например `/dev/sdb` (без партиций).
2. Проверьте: `lsblk -f`, `blkid /dev/sdX`. Файловая система FAT12 находится
   прямо на устройстве `/dev/sdX`, а не на `/dev/sdX1`.
3. Смонтируйте и посмотрите `README.TXT`:

   ```bash
   sudo mkdir -p /mnt/vuesp-msc
   sudo mount -o uid=$(id -u),gid=$(id -g) /dev/sdX /mnt/vuesp-msc
   ls -l /mnt/vuesp-msc
   cat /mnt/vuesp-msc/README.TXT
   ```

4. Запись на диск можно проверить созданием файла; в UART-логе идут строки
   `[MSC] READ/WRITE ...`. Диск находится в RAM — после перезагрузки или
   переподключения изменения пропадают. Размонтируйте перед отключением:
   `sudo umount /mnt/vuesp-msc`.

### `vendor_webusb`

У Vendor-интерфейса нет tty-драйвера, поэтому в `/dev/ttyACM*` он не появляется.
Варианты проверки:

- **WebUSB** в Chrome/Chromium с HTTPS-страницы или `http://localhost`
  (в примере включены `USB.webUSB(true)` и URL `https://vuesp.ru/`).
  Запросите устройство с VID `0x303a`, откройте интерфейс и отправьте байты в
  bulk OUT — устройство вернёт их в bulk IN и продублирует в UART-лог.
  Для другого источника нужно поменять `USB.webUSBURL(...)`.
- **libusb/PyUSB** — найти интерфейс class `0xff` (vendor-specific) и сделать
  bulk transfer; на Linux может понадобиться udev-правило или права root.
- Текст, введённый в UART-мост, уходит в bulk OUT; всё принятое из bulk OUT
  логируется в UART (`[VENDOR] RX ...`) и эхом отправляется обратно.

### `composite_cdc_hid_msc`

В одном устройстве одновременно работают CDC, HID keyboard и MSC:

```bash
lsusb -v -d 303a:0002 | grep -E 'bInterfaceClass|iProduct|iManufacturer'
```

Ожидаются интерфейсы CDC ACM (два интерфейса через IAD), HID и Mass Storage.
На ПК появятся:

- новый `/dev/ttyACM*` для CDC (эхо, как в `cdc_echo`);
- HID keyboard: BOOT или `t` в UART-мониторе `/dev/ttyACM1` печатает
  `hello from vuesp composite`;
- `/dev/sdX` с FAT12 RAM-диском и `README.TXT` (как в `msc_ramdisk`).

Все `begin()` вызываются до `USB.begin()`. В core 2.0.17 CDC резервирует
endpoints `0x03/0x84/0x85`, HID получает duplex endpoint 1, MSC — duplex
endpoint 2; для ESP32-S3 этого хватает. Если при запуске на другой версии core
интерфейсы не перечисляются, смотрите UART-лог на ошибки выделения endpoints
(`No available duplex endpoints`) — тогда комбинацию придётся сократить.

## Важно

- **Прошивка примера заменяет приложение Vuesp** в flash. Чтобы вернуть
  основную прошивку, прошейте корневой проект через UART-мост:

  ```bash
  pio run -e esp32-s3 -t upload --upload-port /dev/ttyACM1
  ```

  При необходимости вернуть и файловую систему: `-t uploadfs`.
- Примеры не участвуют в основной сборке и CI: корневой `pio run` собирает
  только `src/`, а `examples/usb-otg/` имеет собственный `platformio.ini`.
- Host-режим (USB Host) в этих примерах не реализован и в core 2.0.17
  недоступен. Для будущего host-эксперимента понадобится отдельный стек
  (ESP-IDF USB Host / TinyUSB host) и **внешний VBUS 5 В** через OTG-переходник:
  ESP32-S3 не выдаёт питание на VBUS сам.
- HID-примеры управляют реальным ПК. Используйте их осознанно и лучше на
  тестовой машине/виртуальной машине.
