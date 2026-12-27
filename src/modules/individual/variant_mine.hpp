#pragma once
#include <algorithm>
#include <iomanip>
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
    int y = a.y - 1;  // Число завершённых лет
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

// Дата без кавычек, например 2024-01-31.
inline Date readDate(string s) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return {};
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) continue;
        if (s[i] < '0' || s[i] > '9') return {};
    }
    Date a;
    a.y = stoi(s.substr(0, 4));
    a.m = stoi(s.substr(5, 2));
    a.d = stoi(s.substr(8, 2));
    return a;
}

// Читаем три поля в любом порядке.
inline Input parse(string body) {
    if (body.size() > 256) return {};
    if (body.find_first_of("\v\f") != string::npos) return {};
    istringstream in(body);
    Input x;
    string start, end, days;
    char c;
    if (!(in >> c) || c != '{') return {};
    for (int i = 0; i < 3; i++) {
        string key, val;
        if (!(in >> c) || c != '"') return {};
        getline(in, key, '"');
        if (!(in >> c) || c != ':') return {};
        if (key == "days" && days.empty()) {
            in >> ws;
            while (in.peek() >= '0' && in.peek() <= '9')
                days += char(in.get());
            if (days.empty() || days.size() > 7) return {};
            if (days.size() > 1 && days[0] == '0') return {};
            x.days = stoi(days);
        } else {
            if (!(in >> c) || c != '"') return {};
            getline(in, val, '"');
            if (val.empty()) return {};
            if (key == "op" && x.op.empty()) x.op = val;
            else if (key == "start" && start.empty()) start = val;
            else if (key == "end" && end.empty()) end = val;
            else return {};
        }
        if (!(in >> c)) return {};
        if (i < 2 && c != ',') return {};
        if (i == 2 && c != '}') return {};
    }
    if (in >> c) return {};
    x.a = readDate(start);
    if (x.op == "add_days") {
        if (days.empty()) return {};
    } else {
        if (x.op != "age" && x.op != "interval") return {};
        if (end.empty()) return {};
        x.b = readDate(end);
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
    // Если месяц ещё не прошёл целиком, убираем его.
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
