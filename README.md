# TurboTappin

Небольшое Win32-приложение под Windows 11, которое с заданными интервалами имитирует нажатия клавиш и небольшие движения мыши. Интервалы и комбинации зашиты в коде, управление осуществляется через простое окно с кнопками «Старт» и «Стоп».

## Сборка через CMake и Visual Studio 2026

Рекомендуется использовать **Developer PowerShell for VS** (устанавливается вместе с Visual Studio / Build Tools).

Пример последовательности команд из корня проекта:

```powershell
cd D:\Projects\turbo-tappin

cmake -S . -B build-vs2026 -G "Visual Studio 18 2026" -A x64
cmake --build build-vs2026 --config Release
```

Готовый исполняемый файл будет лежать в:

```text
build-vs2026\Release\TurboTappin.exe
```
