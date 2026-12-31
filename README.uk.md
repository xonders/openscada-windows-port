# OpenSCADA для Windows (64-bit)

Українською | **[English](README.md)**

[![Download](https://img.shields.io/github/v/release/xonders/openscada-windows-port?label=download&color=brightgreen)](https://github.com/xonders/openscada-windows-port/releases/latest)
![OpenSCADA](https://img.shields.io/badge/OpenSCADA-0.9.9--5%20LTS-009688)
![Platform](https://img.shields.io/badge/platform-Windows%20x64-0078D6?logo=windows)
![Toolchain](https://img.shields.io/badge/toolchain-MSYS2%20UCRT64%20%7C%20MinGW--w64%20%7C%20Qt5-41CD52)
![Status](https://img.shields.io/badge/status-Beta%20(32%2F49%20modules)-orange)
![License](https://img.shields.io/badge/license-GPL--2.0-blue)

Неофіційний нативний **64-бітний Windows-порт** системи **[OpenSCADA 0.9.9-5 LTS](http://oscada.org)** (актуальний реліз із довготривалою підтримкою — Long-Term Support; оригінальний розробник — Роман Савоченко), зібраний за допомогою MSYS2 UCRT64 / MinGW-w64 GCC та Qt5.

> **Мета проєкту:** запуск OpenSCADA напряму у Windows без WSL, Cygwin або встановленого MSYS2 — як у вигляді портативної теки, так і через інсталятор NSIS.

---

## Завантаження та встановлення

- **Інсталятор (64-bit Windows, ~47.5 MB):** [OpenSCADA-0.9.9-5-LTS-beta2-win64-setup.exe](https://github.com/xonders/openscada-windows-port/releases/download/v0.9.9-5-LTS-beta2/OpenSCADA-0.9.9-5-LTS-beta2-win64-setup.exe)
- **Усі релізи, опис змін і `SHA256SUMS.txt`:** [GitHub Releases](https://github.com/xonders/openscada-windows-port/releases/latest)

Єдиний інсталятор дозволяє обрати один із трьох режимів:
- **Повна версія (усі 30 модулів)** — повний комплект Qt + Web + DAQ + БД + архіви + `busybox-w32` + MIB-файли Net-SNMP.
- **Клієнт віддалених станцій** — легкий клієнт (`QTStarter`, `QTCfg`, `Vision`, `SQLite`, `Transport.SSL` + OpenSSL).
- **Вибіркова** — індивідуальний вибір модулів із автоматичним підключенням логічних і runtime DLL залежностей.

Проєкти користувача в `%USERPROFILE%\.openscada\` зберігаються під час оновлення та видалення.

---

## Основні можливості

- **Нативні виконувані файли GUI і Console:**
  - `openscada.exe` — підсистема Windows GUI (запускається без консольного вікна).
  - `openscada_con.exe` — консольна версія для CLI-параметрів, скриптів і налагодження.
- **Нативний менеджер проєктів у `UI.QTStarter`:** проєкти зберігаються в `%USERPROFILE%\.openscada\` на базі SQLite, резервне копіювання/відновлення через вбудований `tar.exe`, випадаючий список вибору локалі.
- **Повний Qt5 + Web UI стек:** `QTCfg`, `Vision` (із `Qt5Svg` та `FFTW3`), `VCAEngine`, `WebCfg`, `WebCfgD`, `WebUser`, `WebVision` (`libgd` + `FFTW3`).
- **Мережа та промислові протоколи:** `Sockets`, `SSL` (OpenSSL 4.x / TLS 1.3), `SelfSystem`, `HTTP`, `UserProtocol`, `ModBus`, `OPC_UA` (клієнт + сервер), `SNMP` (статичний Net-SNMP 5.9.5.2 + 64 MIB-файли).
- **Бази даних та архіви:** `SQLite`, `DBF`, `DBGate`, `ODBC` (нативна `odbc32.dll`), `PostgreSQL`, `MySQL`/`MariaDB`, `FSArch` (нативний zlib), `DBArch`.
- **Сумісність `Special.FLibSYS.sysCall`:** у комплект входить `busybox-w32` (64-bit UTF-8, GPLv2), який виконується безшумно через `CREATE_NO_WINDOW`.
- **Автономна портативна збірка:** усі необхідні DLL, плагіни Qt, локалізації, іконки та MIB-файли упаковані локально — перевірено під чистим `PATH = C:\Windows\System32;C:\Windows`.

---

## Прогрес портування (32 / 49 модулів)

### ✅ Портовано та перевірено (32 модулі: 2 вбудовані + 30 DLL)

| Підсистема | Модулі | Примітки |
|---|---|---|
| **Вбудовані в ядро** | `Transport.Sockets`, `Protocol.SelfSystem` | Нативна реалізація поверх Winsock2 |
| **БД (6)** | `DB.SQLite`, `DB.DBF`, `DB.DBGate`, `DB.ODBC`, `DB.PostgreSQL`, `DB.MySQL` | `DB.ODBC` працює через системну `odbc32.dll`; `DB.MySQL` — через MariaDB Connector/C |
| **Архіви (2)** | `Archive.FSArch`, `Archive.DBArch` | `FSArch` використовує нативний `zlib` і файлові операції Win32 |
| **Транспорти (1)** | `Transport.SSL` | OpenSSL 4.x / TLS 1.3, неблокуючий BIO поверх Winsock2 |
| **Протоколи (2)** | `Protocol.HTTP`, `Protocol.UserProtocol` | У `HTTP` додано `O_BINARY` для коректної віддачі бінарних ресурсів |
| **UI (8)** | `UI.QTStarter`, `UI.QTCfg`, `UI.Vision`, `UI.VCAEngine`, `UI.WebCfg`, `UI.WebCfgD`, `UI.WebUser`, `UI.WebVision` | Увімкнено `Qt5Svg`; `Vision` за замовчуванням має `VCAstation = *`; `WebCfgD`/`WebVision` — через `libgd` |
| **DAQ (7)** | `DAQ.ModBus` *(+ `Protocol.ModBus`)*, `DAQ.LogicLev`, `DAQ.JavaLikeCalc`, `DAQ.DAQGate`, `DAQ.OPC_UA` *(+ `Protocol.OPC_UA`)*, `DAQ.SNMP`, `DAQ.System` | `SNMP` містить статичний `Net-SNMP 5.9.5.2` + 64 MIB; `DAQ.System` переписано на Win32 API (CPU, RAM, Uptime, FS, Disk I/O, Network, Processes, Power/Battery) |
| **Спеціальні (4)** | `Special.FLibSYS`, `Special.FLibMath`, `Special.FLibComplex1`, `Special.SystemTests` | `FLibSYS`: OpenSSL MD5, FFTW3 FFT, безшумний UTF-8 `sysCall` через `busybox-w32` |

### 🟡 У планах / Дорожня карта

| Модуль | Статус | Примітки |
|---|---|---|
| `Transport.Serial` | Відкладено | Потрібна реалізація COM-портів Win32 (`CreateFile` / `DCB` / `COMMTIMEOUTS`) та фізичне обладнання для тестування |
| `DAQ.Siemens` | Кандидат | S7 ISO-on-TCP поверх Winsock2 (`libnodave`); Linux-залежний Hilscher CIF буде виключено |
| `DAQ.BlockCalc` | Опціонально | Калькулятор блок-схем (без зовнішніх залежностей); низький практичний пріоритет |

### ⚪ Не планується / Нішеві модулі (8 модулів)

Рідко використовуються у практичних Windows-впровадженнях і виключені з базового обсягу, щоб не тягнути зайві залежності та не ускладнювати супровід (PR вітаються):

- **Рідкісні БД:** `DB.FireBird`, `DB.LDAP`
- **Нішеві DAQ:** `DAQ.DCON`, `DAQ.MMS`, `DAQ.AMRDevs`, `DAQ.FT3`, `DAQ.BFN`, `DAQ.SoundCard`

### ❌ Поза обсягом / Не будуть портуватись (Linux-only драйвери — 6 модулів)

Ці модулі прив’язані до ядерних API Linux, закритих 32-бітних x86/ARM бібліотек Linux або прошивок конкретних Linux-контролерів і **не портуватимуться на Windows**:

- `DAQ.Comedi` — ядерний фреймворк Linux `comedilib` / `/dev/comedi*`
- `DAQ.GPIO` — Linux `sysfs` / GPIO вбудованих плат
- `DAQ.ICP_DAS` — закриті статичні бібліотеки Linux x86-32 / ARM (`libi8k`)
- `DAQ.DiamondBoards` — Linux x86-32 драйвер плат Diamond Systems (`libdscud`)
- `DAQ.Fastwel` — Linux x86-32 драйвер Fastwel FBUS/DIO
- `DAQ.SMH2Gi` — інтерфейс прошивки Linux-контролера Segnetics SMH 2Gi

---

## Відомі обмеження (Beta)

- **`DAQ.System`:** Linux-специфічні джерела `Sensors` (`lm-sensors`/`hwmon`) і `HddSmart` (`smartctl`) коректно вимкнені на Windows; лічильники inode у `FS` повертають `EVAL`.
- **`UI.QTStarter`:** запуск другого екземпляра `QTStarter`, поки проєкт згорнутий у системний трей, показує попередження про вже запущений проєкт.
- **`DAQ.ModBus`:** TCP/UDP режими працюють; послідовні лінії RTU/ASCII очікують портування `Transport.Serial`.

---

## Збірка з вихідного коду (MSYS2 UCRT64)

В оболонці **MSYS2 UCRT64**:

```bash
# 1. Встановлення інструментів і залежностей
pacman -Syu --noconfirm
pacman -S --needed --noconfirm $(grep -v '^#' win32/deps.txt | xargs)

# 2. Збірка OpenSCADA (при першому запуску автоматично збирає статичний Net-SNMP 5.9.5.2)
./win32/build.sh

# 3. Формування автономної портативної теки -> dist-win32/OpenSCADA-Client/
./win32/package.sh
# Або легкий профіль клієнта (QTStarter, QTCfg, Vision, SQLite, SSL):
# PROFILE=client PKG_DIR=dist-win32/OpenSCADA-Client-Lite ./win32/package.sh

# 4. (Опціонально) Створення єдиного NSIS-інсталятора (Повна / Клієнт / Вибіркова)
./win32/make_installer.sh
# -> dist-win32/OpenSCADA-0.9.9-5-LTS-beta2-win64-setup.exe
```

### Режими єдиного Windows-інсталятора

NSIS-інсталятор (`dist-win32/OpenSCADA-*-win64-setup.exe`) об’єднує три варіанти встановлення в одному файлі:

- **Повна версія (усі 30 модулів):** повний комплект Qt + Web + DAQ + БД + архіви + `busybox-w32` + MIB-файли Net-SNMP.
- **Клієнт віддалених станцій:** легка робоча станція для підключення до віддалених серверів (`Transport.Sockets`, `Protocol.SelfSystem`, `Transport.SSL`/OpenSSL, `DB.SQLite`, `UI.QTStarter`, `UI.QTCfg`, `UI.Vision`; використовує `oscada_start_client.xml` без `FSArch` і серверних слухачів).
- **Вибіркова:** індивідуальний вибір модулів по групах із автоматичним підключенням логічних залежностей (`UI.Web*` → `Protocol.HTTP`, `UI.WebVision` → `UI.VCAEngine`) та потрібних runtime DLL (`OpenSSL`, `SNMP`, `PostgreSQL`, `MariaDB`, `libgd`).

Детальніше про структуру збірки, запуск і пакування див. у [`win32/README.md`](win32/README.md).

---

## Структура репозиторію та оновлення з upstream

```text
openscada/    Вихідний код OpenSCADA (без версії в назві теки для зручного rebase)
data/         Дані OpenSCADA, іконки та бібліотеки прикладів
win32/        Скрипти збірки, пакування, Net-SNMP, NSIS та busybox.exe
```

- Гілка `upstream` (тег `upstream/0.9.9`, OpenSCADA `0.9.9-5 LTS`) — незмінений офіційний реліз OpenSCADA.
- Гілка `win32-0.9.9` — атомарні коміти Windows-адаптації поверх `upstream/0.9.9`.

Оновлення на наступну версію (наприклад, `0.9.10`):

```bash
git checkout upstream
# Замінити вміст openscada/ і data/ на новий реліз, закомітити й поставити тег upstream/0.9.10
git checkout -b win32-0.9.10 win32-0.9.9
git rebase upstream/0.9.10
```

---

## Ліцензія та подяки

- **OpenSCADA** та цей порт поширюються під ліцензією **GNU General Public License v2.0** — див. [`LICENSE`](LICENSE).
- Оригінальний проєкт OpenSCADA: Роман Савоченко — [oscada.org](http://oscada.org).
- Сторонні компоненти у бінарних збірках: `busybox-w32` (GPLv2), Net-SNMP (BSD), Qt5 (LGPL), OpenSSL, SQLite3, PostgreSQL `libpq`, MariaDB Connector/C, `libgd`, FFTW3, zlib, PCRE2.
