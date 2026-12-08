# luna-json (v1.0.1 · cross-platform: win11 + nextos)

Официальная кроссплатформенная NPABI-библиотека JSON (RFC 8259) для **LunaC++26/29** (`win11` и `nextos-v4`) с автоматической compile-time рефлексией структур (C++26 P1061 structured bindings pack + P2662 pack indexing) — **0 `#include`**, без макросов и без внешних зависимостей.

## Установка и обновление

```powershell
# Установка в проект (.lpm/packages/luna-json)
lpm add luna-json

# Обновление до 1.0.1
lpm update && lpm add luna-json@1.0.1
```

## Использование

```cpp
import luna.std;
import json.value;
import json.reflect;

struct User {
    std::string name;
    int age;
    bool active;
    std::vector<std::string> roles;
    std::optional<std::string> nickname;
};

int main() {
    User u{.name = "Roman", .age = 21, .active = true, .roles = {"compiler", "lpm"}, .nickname = std::string("tozhievr")};

    // Сериализация структуры в JSON (pretty-print с отступом 2)
    std::string text = json::to_json(u, 2);

    // Десериализация обратно в структуру с проверкой ошибок (std::expected)
    auto parsed = json::from_json<User>(text);
    if (parsed) {
        std::println("User: {parsed->name}, roles={parsed->roles.size()}");
    }
    return 0;
}
```

## Тестирование и бенчмарки

Запуск unit-тестов (`tests/unit.cpp`):
```powershell
lunac --stdlib=win11 tests/unit.cpp -o unit_test.exe && .\unit_test.exe
```
Результат: **ALL PASS (3/3 suites)** — round-trip рефлексия, `std::optional`/`std::vector`/вложенные структуры, экранирование, научная нотация, точные `line:col` ошибки парсинга, `static_assert` инварианты рефлексии.

Запуск бенчмарка (`bench/bench.cpp`, `-O3`, 10 000 итераций, payload 161 B):

| Операция | Время (10k ops) | Скорость (ops/s) | Пропускная способность |
|---|---:|---:|---:|
| `json::parse()` | 16.94 ms | 590 221 ops/s | **90.62 MB/s** |
| `json::to_json<User>()` | 17.50 ms | 571 474 ops/s | — |
| `json::from_json<User>()` | 18.89 ms | 529 394 ops/s | — |

## Качество кода
- **NPABI**: 0 `#include` во всех модулях (`json/value.ixx`, `json/reflect.ixx`).
- **Статический анализ**: `lunalint --sound=strict` — 0 ошибок.
