#pragma once
#include <algorithm>
#include <iomanip>
#include <map>
#include <regex>
#include <sstream>
#include <string>

namespace TaskVariant {
using namespace std;

struct Date { int d, m, y; };
struct Input {
    string op;
    Date a{}, b{};
    int days = 0;
};
struct Output {
    string op;
    Date end{};
    int years = 0, months = 0, days = 0, total = 0;
};

inline int daysInMonth(int m, int y) {
    int len[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (m == 2 && (y % 400 == 0 || (y % 4 == 0 && y % 100 != 0)))
        return 29;
    return len[m - 1];
}

inline bool valid(Date a) {
    return a.y >= 1 && a.y <= 9999 && a.m >= 1 && a.m <= 12
        && a.d >= 1 && a.d <= daysInMonth(a.m, a.y);
}

inline int dayNumber(Date a) {
    int y = a.y - 1;
    int n = 365*y + y/4 - y/100 + y/400 + a.d;
    for (int m = 1; m < a.m; ++m)
        n += daysInMonth(m, a.y);
    return n;
}

inline Date addMonths(Date a, int n) {
    int k = a.m - 1 + n;
    a.y += k / 12;
    a.m = k % 12 + 1;
    a.d = min(a.d, daysInMonth(a.m, a.y));
    return a;
}

inline Date addDays(Date a, int n) {
    a.d += n;
    while (a.d > daysInMonth(a.m, a.y)) {
        a.d -= daysInMonth(a.m, a.y);
        ++a.m;
        if (a.m == 13) {
            a.m = 1;
            ++a.y;
        }
    }
    return a;
}

// Дата в кавычках. Проверка календарных границ выполняется отдельно.
inline Date readDate(const string& s) {
    static const regex form(R"re("[0-9]{4}-[0-9]{2}-[0-9]{2}")re");
    if (!regex_match(s, form)) return {};
    return {stoi(s.substr(9,2)), stoi(s.substr(6,2)), stoi(s.substr(1,4))};
}

// Плоский объект из трёх полей в любом порядке.
inline Input parse(const string& body) {
    if (body.size() > 256) return {};
    static const regex pairRx(
        R"re([ \r\n\t]*"([a-z]+)"[ \r\n\t]*:[ \r\n\t]*)re"
        R"re(("[a-z0-9_-]+"|0|[1-9][0-9]{0,6})[ \r\n\t]*([,}]))re");
    size_t i = body.find_first_not_of(" \r\n\t");
    if (i == string::npos || body[i] != '{') return {};
    ++i;
    map<string,string> f;
    for (int j = 0; j < 3; ++j) {
        smatch m;
        if (!regex_search(body.begin()+i, body.end(), m, pairRx,
                          regex_constants::match_continuous)) return {};
        if (m[3] != (j == 2 ? "}" : ",")) return {};
        if (!f.emplace(m[1].str(), m[2].str()).second) return {};
        i += m.length();
    }
    if (body.find_first_not_of(" \r\n\t", i) != string::npos) return {};

    Input x;
    x.a = readDate(f["start"]);
    if (f["op"] == "\"add_days\"") {
        if (!f.count("days") || f["days"][0] == '"') return {};
        x.op = "add_days";
        x.days = stoi(f["days"]);
    } else {
        if (f["op"] == "\"interval\"") x.op = "interval";
        if (f["op"] == "\"age\"") x.op = "age";
        x.b = readDate(f["end"]);
    }
    return x;
}

inline string validate(const Input& x) {
    if (x.op.empty()) return "Проверьте операцию, поля и формат JSON";
    if (!valid(x.a)) return "Некорректная начальная дата";
    if (x.op == "add_days") {
        int limit = dayNumber({31,12,9999}) - dayNumber(x.a);
        if (x.days < 0 || x.days > limit) return "Число дней вне диапазона";
    } else {
        if (!valid(x.b)) return "Некорректная конечная дата";
        if (dayNumber(x.b) < dayNumber(x.a))
            return "Конечная дата раньше начальной";
    }
    return "";
}

inline Output calculate(const Input& x) {
    Output out;
    out.op = x.op;
    if (x.op == "add_days") {
        out.end = addDays(x.a, x.days);
        return out;
    }
    int m = 12*(x.b.y - x.a.y) + x.b.m - x.a.m;
    Date t = addMonths(x.a, m);
    if (dayNumber(t) > dayNumber(x.b)) {
        --m;
        t = addMonths(x.a, m);
    }
    out.years = m / 12;
    out.months = m % 12;
    out.days = dayNumber(x.b) - dayNumber(t);
    out.total = dayNumber(x.b) - dayNumber(x.a);
    return out;
}

inline string to_json(const Output& o) {
    ostringstream s;
    s << "{\"op\":\"" << o.op << "\"";
    if (o.op == "add_days") {
        s << ",\"date\":\"" << setfill('0') << setw(4) << o.end.y
          << '-' << setw(2) << o.end.m << '-' << setw(2) << o.end.d << '"';
    } else {
        s << ",\"years\":" << o.years << ",\"months\":" << o.months
          << ",\"days\":" << o.days << ",\"total_days\":" << o.total;
    }
    return s.str() + "}";
}
}
