# Плагин TabLock для Notepad++

[English version](README.md)

TabLock удерживает Notepad++ на текущем документе, сохраняя безопасный ввод и
редактирование. Плагин предотвращает случайное переключение приложений, команды
меню, закрытие окна и переход к другим документам.

## Что делает плагин

После включения TabLock:

- закрепляет текущий документ по его Notepad++ Buffer ID;
- разворачивает Notepad++ в безрамочное окно поверх остальных на текущем мониторе;
- скрывает меню, панель инструментов, вкладки и строку состояния;
- разрешает обычный ввод, навигацию, выделение, отмену, повтор и Select All;
- при включённой настройке разрешает работу с буфером обмена;
- разрешает Save и автосохранение только для документа, у которого уже есть файл;
- сразу принимает новый или безымянный документ, не задавая вопрос о сохранении;
- возвращает закреплённый документ, если был активирован другой буфер;
- блокирует распространённые сочетания Windows, функциональные клавиши,
  небезопасные команды Notepad++, закрытие окна и клики вне защищённого окна;
- выключает режим после непрерывного удержания Escape в течение заданного времени.

Низкоуровневые keyboard/mouse hooks работают в отдельных потоках с собственным
циклом сообщений. Плагин не подключается к сети, не собирает телеметрию и не
запускает отдельный процесс.

## Важное ограничение

TabLock — удобное пользовательское ограничение, а не граница безопасности
Windows. Он не заменяет Assigned Access, Family Safety, отдельную ограниченную
учётную запись, AppLocker/WDAC и другие системные политики.

Ctrl+Alt+Delete, secure desktop, инструменты с повышенными правами, debugger,
automation, другое устройство ввода, другой desktop/session или завершение и
изменение процесса Notepad++ могут обойти режим. Плагин защищает от случайных
действий, но не от намеренного выхода администратора или другого процесса.

## Установка

1. Скачайте `TabLock-1.0-x64.zip` в разделе «Скачать» ниже.
2. Закройте все окна Notepad++.
3. Создайте `%ProgramFiles%\Notepad++\plugins\TabLock`, если папки ещё нет.
4. Извлеките единственный файл `TabLock.dll` в эту папку.
5. Запустите Notepad++ и выберите `Плагины > TabLock > Enabled`.

Для выхода удерживайте <kbd>Escape</kbd> непрерывно пять секунд. Для удаления
закройте Notepad++ и удалите папку плагина `TabLock`.

## Настройка

TabLock работает без конфигурационного файла. Чтобы изменить значения по
умолчанию, скопируйте `TabLock.ini.example` в каталог конфигурации плагинов
Notepad++ под именем `TabLock.ini`.

Доступные параметры:

- `EscapeHoldMs` — время удержания для выхода, от 1000 до 30000 мс;
- `AutoSave` — периодически сохранять документ с существующим файлом;
- `AutoSaveIntervalMs` — интервал автосохранения, от 1000 до 600000 мс;
- `AllowClipboard` — разрешить Ctrl+C, Ctrl+X и Ctrl+V;
- `DebugLog` — выводить технические события через `OutputDebugString` в debug-сборке.

Текущие значения, версия, лицензия и ссылка на проект показаны в
`Плагины > TabLock > Settings / About...`.

## Совместимость

- Windows x64
- Notepad++ x64
- Протестировано с Notepad++ 8.9.7

## Сборка

Необходимы Windows x64, CMake 3.21 или новее, а также Visual Studio 2022 Build
Tools либо MinGW-w64 с компилятором ресурсов.

Visual Studio:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
cpack --config build/CPackConfig.cmake -C Release -B dist
```

MinGW-w64 с Ninja:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Готовый release-архив содержит только `TabLock.dll` в корне.

## Лицензия

TabLock распространяется на условиях
[GNU General Public License v3.0 или более поздней версии](LICENSE).
Сведения о заголовках интерфейсов Notepad++ и Scintilla приведены в
[THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).

## Скачать

[![GitHub Latest](https://img.shields.io/github/v/release/numbereleven-a/NotepadPP_TabLock)](https://github.com/numbereleven-a/NotepadPP_TabLock/releases/latest)
[![GitHub Downloads](https://img.shields.io/github/downloads/numbereleven-a/NotepadPP_TabLock/total)](https://github.com/numbereleven-a/NotepadPP_TabLock/releases)

## ☕ Поддержать разработку

Если проект оказался полезен, вы можете поддержать его дальнейшее развитие.

- **Boosty** — [boosty.to/numbereleven](https://boosty.to/numbereleven)
- **Telegram Wallet** — USDT в сети TON

![QR-код кошелька TON](.github/assets/TON.png)

~~~
UQCPR4mSZ_FgQ54Ng-0pHg8ZuBA3OtPQFccw9CKCyFGWBPFU
~~~

Спасибо за поддержку!
