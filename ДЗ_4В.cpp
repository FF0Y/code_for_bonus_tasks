#include <algorithm>
#include <chrono>
#include <stdexcept>
#include <string>
#include <vector>
#include <cctype>
#include <iomanip>
#include <iostream>
using namespace std;

vector<int> power(int a) {
    vector<int> ans;
    for (int s = a; ; s = (s - 1) & a) {
        ans.push_back(s);
        if (s == 0) return ans;
    }
}

bool subset(int a, int b) {
    return (a & b) == a;
}

int cardinality(int a) {
    int count = 0;
    while (a > 0) {
        count += a & 1;
        a >>= 1;
    }
    return count;
}

string normalize(string s) {
    string signs[] = {"∪", "∩", "∖", "△", "¬", "−"};
    string simple = "|&-^~-";
    for (int i = 0; i < 6; ++i) {
        size_t pos = s.find(signs[i]);
        while (pos != string::npos) {
            s.replace(pos, signs[i].size(), 1, simple[i]);
            pos = s.find(signs[i], pos + 1);
        }
    }
    string result;
    for (unsigned char ch : s)
        if (!isspace(ch)) result += ch;
    return result;
}

struct Parser {
    string s;
    size_t pos = 0;

    string atom() {
        if (pos == s.size())
            throw invalid_argument("Ожидалось выражение в конце");
        char c = s[pos++];
        if (c == '~') return atom() + '~';
        if (c == '(') {
            string part = expr(0);
            if (s[pos] != ')')
                throw invalid_argument("Нет закрывающей скобки");
            ++pos;
            return part;
        }
        if ('A' <= c && c <= 'Z') return string(1, c);
        throw invalid_argument("Ожидалась переменная или скобка");
    }

    // Записываем операцию после обоих аргументов.
    string expr(int level) {
        if (level == 3) return atom();
        static const string ops[] = {"|", "^", "&-"};
        string a = expr(level + 1);
        while (pos < s.size() &&
               ops[level].find(s[pos]) != string::npos) {
            char op = s[pos++];
            a += expr(level + 1);
            a += op;
        }
        return a;
    }

    string parse() {
        string result = expr(0);
        if (pos != s.size())
            throw invalid_argument(string("Лишний символ ") + s[pos]);
        return result;
    }
};

int calc(const string& code, const int values[], int mask,
         vector<int>& stack) {
    int top = 0;
    for (char c : code) {
        if ('A' <= c && c <= 'Z') {
            stack[top++] = values[c - 'A'];
        } else if (c == '~') {
            stack[top - 1] ^= mask;
        } else {
            int b = stack[--top];
            int& a = stack[top - 1];
            if (c == '|') a |= b;
            if (c == '&') a &= b;
            if (c == '-') a &= mask ^ b;
            if (c == '^') a ^= b;
        }
    }
    return stack[0];
}

void printSet(int a) {
    cout << "{";
    for (int i = 1; a; ++i, a >>= 1) {
        if (a & 1) {
            cout << i;
            if (a > 1) cout << ", ";
        }
    }
    cout << "}";
}

unsigned long long check(string eq, int n, bool fast) {
    eq = normalize(eq);
    if (n < 1 || n > 8 || count(eq.begin(), eq.end(), '=') != 1)
        throw invalid_argument("Нужно 1 <= n <= 8 и одно равенство");
    size_t p = eq.find('=');
    string left = Parser{eq.substr(0, p)}.parse();
    string right = Parser{eq.substr(p + 1)}.parse();
    vector<int> names;
    for (char c = 'A'; c <= 'Z'; ++c)
        if (eq.find(c) != string::npos) names.push_back(c - 'A');

    int mask = (1 << (fast ? 1 : n)) - 1;
    int a[26] = {};
    vector<int> stack(eq.size());
    unsigned long long checked = 0;
    while (true) {
        ++checked;
        if (calc(left, a, mask, stack) != calc(right, a, mask, stack)) {
            cout << "Опечатка. ";
            for (int id : names) {
                cout << char('A' + id) << " = ";
                printSet(a[id]);
                cout << " ";
            }
            cout << '\n';
            return 0;
        }
        // Как счётчик с цифрами от 0 до mask.
        int i = int(names.size()) - 1;
        while (i >= 0 && a[names[i]] == mask) {
            a[names[i]] = 0;
            --i;
        }
        if (i < 0) return checked;
        ++a[names[i]];
    }
}

int main(int argc, char* argv[]) {
    vector<string> tests = {"~(A|B)=~A&~B", "~(A&B)=~A|~B",
        "A&(B|C)=A&B|A&C", "~~A=A", "A-B=A", "A^B=B^A",
        "(A-B)-C=A-(B-C)", "A|B)=B"};
    if (argc > 1) tests = {argv[1]};
    for (const string& eq : tests) {
        cout << eq << '\n';
        try {
            int n = argc > 2 ? stoi(argv[2]) : 3;
            for (bool fast : {false, true}) {
                auto k = check(eq, n, fast);
                if (k) cout << "Закон. Проверено " << k << '\n';
            }
        } catch (const exception& e) {
            cout << e.what() << '\n';
        }
    }
    if (argc > 1) return 0;

    string eq = "A&(B|C|D)=A&B|A&C|A&D";
    using Clock = chrono::steady_clock;
    cout << fixed << setprecision(6);
    for (int n = 1; n <= 8; ++n) {
        for (bool fast : {false, true}) {
            int runs = fast || n <= 3 ? 1000 : (n == 4 ? 10 : 1);
            auto begin = Clock::now();
            unsigned long long result = 0;
            for (int i = 0; i < runs; ++i)
                result = check(eq, n, fast);
            chrono::duration<double, milli> time = Clock::now() - begin;
            cout << n << " " << fast << " " << result << " "
                 << time.count() / runs << endl;
        }
    }
}
