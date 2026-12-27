#pragma once
#include "variant_mine.hpp"
#include "../../json.hpp"

namespace TaskVariant {
inline string run_tests() {
    struct Case { string name, body, expected; };
    // Пустой эталон означает, что запрос должен быть отклонён.
    Case tests[] = {
        {"Конец января",
         R"({"op":"interval","start":"2024-01-31","end":"2024-03-01"})",
         R"({"op":"interval","years":0,"months":1,"days":1,"total_days":30})"},
        {"Возраст",
         R"({"op":"age","start":"2008-07-13","end":"2026-07-14"})",
         R"({"op":"age","years":18,"months":0,"days":1,"total_days":6575})"},
        {"До дня рождения",
         R"({"op":"age","start":"2007-03-01","end":"2026-02-28"})",
         R"({"op":"age","years":18,"months":11,"days":27,"total_days":6939})"},
        {"Одна дата",
         R"({"op":"interval","start":"2024-06-10","end":"2024-06-10"})",
         R"({"op":"interval","years":0,"months":0,"days":0,"total_days":0})"},
        {"29 февраля",
         R"({"op":"age","start":"2020-02-29","end":"2021-02-28"})",
         R"({"op":"age","years":1,"months":0,"days":0,"total_days":365})"},
        {"Вековой год",
         R"({"op":"interval","start":"1900-02-28","end":"1900-03-01"})",
         R"({"op":"interval","years":0,"months":0,"days":1,"total_days":1})"},
        {"Год кратен 400",
         R"({"op":"interval","start":"2000-02-28","end":"2000-03-01"})",
         R"({"op":"interval","years":0,"months":0,"days":2,"total_days":2})"},
        {"Весь диапазон",
         R"({"op":"interval","start":"0001-01-01","end":"9999-12-31"})",
         R"({"op":"interval","years":9998,"months":11,"days":30,"total_days":3652058})"},
        {"Ноль дней",
         R"({"op":"add_days","start":"0001-01-01","days":0})",
         R"({"op":"add_days","date":"0001-01-01"})"},
        {"Смена года",
         R"({"op":"add_days","start":"2025-12-31","days":1})",
         R"({"op":"add_days","date":"2026-01-01"})"},
        {"Переход на 29.02",
         R"({"op":"add_days","start":"2024-02-28","days":1})",
         R"({"op":"add_days","date":"2024-02-29"})"},
        {"Верхняя граница",
         R"({"op":"add_days","start":"0001-01-01","days":3652058})",
         R"({"op":"add_days","date":"9999-12-31"})"},
        {"31 апреля",
         R"({"op":"interval","start":"2026-04-31","end":"2026-05-01"})",
         R"()"},
        {"29.02.1900",
         R"({"op":"age","start":"1900-02-29","end":"2000-01-01"})",
         R"()"},
        {"Обратный порядок",
         R"({"op":"age","start":"2001-01-01","end":"2000-01-01"})",
         R"()"},
        {"Нет конца",
         R"({"op":"interval","start":"2026-01-01"})",
         R"()"},
        {"Минус один",
         R"({"op":"add_days","start":"2001-01-01","days":-1})",
         R"()"},
        {"Выход за год 9999",
         R"({"op":"add_days","start":"9999-12-31","days":1})",
         R"()"},
        {"Дробное число",
         R"({"op":"add_days","start":"2026-01-01","days":1.5})",
         R"()"},
        {"Повтор ключа",
         R"({"op":"age","start":"2000-01-01","start":"2001-01-01"})",
         R"()"},
    };
    int passed = 0, count = 0;
    JArr items;
    for (const auto& test : tests) {
        Input x = parse(test.body);
        bool ok = !validate(x).empty() ? test.expected.empty()
                  : to_json(calculate(x)) == test.expected;
        if (ok) ++passed;
        JObj row;
        row.int_("id", ++count);
        row.str("name", test.name);
        row.str("status", ok ? "PASSED" : "FAILED");
        items.add(row.str());
    }
    JObj report;
    report.int_("passed", passed);
    report.int_("total_tests", count);
    report.raw("tests", items.str());
    return report.str();
}
}
