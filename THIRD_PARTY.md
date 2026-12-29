# Сторонние компоненты и ресурсы

Инвентаризация относится к локальной поставке KrenexMC 1.0 для Windows x64. Проверены файлы лицензий в кэше сборки, в ZIP и на сайте. Это перечень компонентов для владельца проекта. Решение о публикации остаётся за ним.

| Компонент | Источник и условия | Что поставляется |
| --- | --- | --- |
| Microsoft.Web.WebView2 1.0.2903.40 | [NuGet](https://www.nuget.org/packages/Microsoft.Web.WebView2/1.0.2903.40), текст с условиями Microsoft в LICENSE.txt пакета | WebView2Loader.dll, webview2-LICENSE.txt и webview2-NOTICE.txt |
| Microsoft Edge WebView2 Runtime | [Установка Runtime](https://learn.microsoft.com/en-us/microsoft-edge/webview2/concepts/distribution) | Используется установленный в Windows Runtime. Установщик не включён |
| nlohmann/json 3.12.0 | [MIT](https://github.com/nlohmann/json/blob/v3.12.0/LICENSE.MIT) | Код в EXE и json-LICENSE.txt |
| miniz 3.0.2 | [Условия MIT](https://github.com/richgel999/miniz/blob/3.0.2/LICENSE) | Код в EXE и miniz-LICENSE.txt |
| w64devkit 2.12.1 | [Набор инструментов](https://github.com/skeeto/w64devkit/releases/tag/v2.12.1). Проверить применимость [GCC Runtime Library Exception](https://www.gnu.org/licenses/gcc-exception-3.1.html) к выбранной статической линковке перед внешним выпуском | Компилятор остаётся в кэше. К ZIP приложен COPYING.MinGW-w64-runtime.txt из набора инструментов |
| Rubik и Jersey | SIL Open Font License 1.1 | С файлами TTF включены [rubik-OFL.txt](assets/rubik-OFL.txt) и [jersey-OFL.txt](assets/jersey-OFL.txt) |
| Manrope | SIL Open Font License 1.1 | На сайте сохранён [OFL.txt](website/assets/OFL.txt) для WOFF2 |
| Inno Setup 7 | [Inno Setup License](https://jrsoftware.org/files/is/license.txt). © 1997–2026 Jordan Russell, отдельные компоненты © 2000–2026 Martijn Laan | Установщик и деинсталлятор Windows. Компилятор в репозиторий не входит. |
| Playwright Core | [Apache-2.0](https://github.com/microsoft/playwright/blob/main/LICENSE) | Вспомогательные тесты. Библиотека отсутствует в поставке |

## Происхождение графики

KrenexMC — неофициальный проект Krenex Team для Minecraft. Он не связан с Mojang или Microsoft и не одобрен ими.

Прежние изображения исключены из поставки. Нет подтверждения условий их повторного распространения с открытым исходным кодом.

Новые фоны приложения, пейзаж сайта и миниатюры создаёт [scenes.cjs](tools/scenes.cjs) из геометрических примитивов. [graphics.cjs](tools/graphics.cjs) строит знак, иконки и аватар из контуров и снимает локальный интерфейс на синтетических профилях в Edge. Графику мастера формирует [brand.cpp](setup/brand.cpp) из значка проекта. Для воспроизведения с доступными Edge и playwright-core выполните «node tools/graphics.cjs». Растеризация зависит от версии браузера. Лицензия кода проекта не даёт прав на чужие товарные знаки или шрифты.

Шрифты Rubik, Jersey и Manrope поставляются с текстами [SIL OFL 1.1](https://openfontlicense.org/open-font-license-official-text/). Сохранены указания авторства, включая сведения из обоих WOFF2.

## Перед публикацией

- Сверьте описание выпуска с [правилами Minecraft](https://www.minecraft.net/en-us/usage-guidelines) и укажите доступный контакт команды для обращений.
- Игра, Java, моды, загрузчики и authlib-injector отсутствуют в архиве KrenexMC. Приложение получает их по запросу. Перед изменением способа распространения проверьте условия каждого поставщика.
- Код KrenexMC распространяется по [MIT](LICENSE). В архиве текст лицензии находится в LICENSE.txt. Для сторонних библиотек и шрифтов действуют их собственные условия.
