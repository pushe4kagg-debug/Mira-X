# Исходный код Mira X 6.5

Начните с [mira.c](mira.c). Здесь создаются окна, отрисовывается прицел, загружаются настройки и обрабатываются действия пользователя. Остальные части программы подключаются из файлов `.h`.

| Что вас интересует | Где искать |
| --- | --- |
| Рисование и анимация | [pixel_edit.h](pixel_edit.h), [pixel_ui.h](pixel_ui.h) |
| Палитра и оформление | [color.h](color.h), [style.h](style.h), [symbols.h](symbols.h) |
| Коллекция и сведения об играх | [collection.h](collection.h), [game_info.h](game_info.h) |
| Клавиши и проверка конфликтов | [input.h](input.h), [physical.h](physical.h), [conflicts.h](conflicts.h) |
| Настройки и показатели нагрузки | [settings.h](settings.h), [performance.h](performance.h) |
| Проверка обновлений и открытый ключ | [update.h](update.h), [release_key.h](release_key.h) |
| Мини-игры | [arcade.h](arcade.h), [arcade_ui.h](arcade_ui.h), [canvas.h](canvas.h) |
| Значок, сведения о программе и параметры Windows | [mira.ico](mira.ico), [mira.rc](mira.rc), [mira.manifest](mira.manifest) |
| Установщик | [setup.nsi](setup.nsi) |
| Проверки и тестовое окно | [tests.c](tests.c), [tests64.h](tests64.h), [dummy.c](dummy.c) |

## Сборка

Скачайте [архив проекта](https://github.com/pushe4kagg-debug/Mira-X/archive/refs/heads/main.zip) и распакуйте его. В Windows x64 добавьте Zig 0.14.1 и NSIS 3.13 в PATH. Из папки `src` запустите [build.cmd](build.cmd) для сборки приложения или [build-setup.cmd](build-setup.cmd) для сборки приложения и установщика.

[Подробная инструкция и тесты](BUILD.txt) · [Руководство пользователя](MiraX.txt) · [Лицензия на значки Octicons](Octicons.txt)
