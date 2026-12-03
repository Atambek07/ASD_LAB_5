#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace std;

// ---------------------------------------------------------------------------
//  ГЛОБАЛЬНАЯ ИСТОРИЯ КЛЮЧЕЙ (как в Lab5_Dynamic.cpp)
// ---------------------------------------------------------------------------
const int MAX_HISTORY = 10000;

struct KeyHistory {
    int keys[MAX_HISTORY];
    int count;
};

KeyHistory g_history = {{0}, 0};
bool g_eof = false;
bool g_quiet = false;

bool isKeyUsed(int key) {
    for (int i = 0; i < g_history.count; ++i) {
        if (g_history.keys[i] == key) return true;
    }
    return false;
}

bool registerKey(int key) {
    if (g_history.count >= MAX_HISTORY) return false;
    g_history.keys[g_history.count++] = key;
    return true;
}

// Ввод целого числа с повтором при ошибке; false — конец ввода
bool inputInt(const string& prompt, int& value) {
    while (true) {
        cout << prompt;
        if (cin >> value) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // остаток строки
            return true;
        }
        if (cin.eof()) { g_eof = true; return false; }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Ошибка: нужно целое число. Повторите.\n";
    }
}

bool canCreateKey(int key) {
    if (key <= 0) return false;
    if (isKeyUsed(key)) {
        cout << "Ошибка: ключ " << key << " уже используется.\n";
        return false;
    }
    if (g_history.count >= MAX_HISTORY) {
        cout << "Ошибка: история ключей переполнена.\n";
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
//  СПИСОК
// ---------------------------------------------------------------------------
struct Node {
    int key;
    int data;
    Node* next;
};

struct List {
    Node* head;
    Node* tail;
    int size;
    bool circular;
};

void initList(List& list) {
    list.head = nullptr;
    list.tail = nullptr;
    list.size = 0;
    list.circular = false;
}

bool isEmpty(const List& list) {
    return list.size == 0;
}

bool append(List& list, int key, int data) {
    if (!canCreateKey(key)) return false;
    Node* node = new Node;
    if (node == nullptr) return false;
    node->key = key;
    node->data = data;
    node->next = nullptr;
    if (list.size == 0) {
        list.head = node;
        list.tail = node;
    } else {
        list.tail->next = node;
        list.tail = node;
    }
    ++list.size;
    registerKey(key);
    return true;
}

void clearList(List& list) {
    if (list.size == 0) return;
    Node* current = list.head;
    for (int i = 0; i < list.size; ++i) {
        Node* next = current->next;
        delete current;
        current = next;
    }
    initList(list);
}

// ---------------------------------------------------------------------------
//  СИМВОЛЫ: в узле хранится код символа (UTF-8 -> число), поэтому
//  русская "А" занимает один узел, а не два байта
// ---------------------------------------------------------------------------
vector<int> decodeUtf8(const string& s) {
    vector<int> result;
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        int len = 1, cp = c;
        if ((c >> 5) == 6) { len = 2; cp = c & 0x1F; }
        else if ((c >> 4) == 14) { len = 3; cp = c & 0x0F; }
        else if ((c >> 3) == 30) { len = 4; cp = c & 0x07; }
        if (i + len > s.size()) { len = 1; cp = c; } // обрезанный символ берём как байт
        for (int k = 1; k < len; ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
        result.push_back(cp);
        i += len;
    }
    return result;
}

string symbolText(int cp) {
    string r;
    if (cp < 0x80) r += static_cast<char>(cp);
    else if (cp < 0x800) {
        r += static_cast<char>(0xC0 | (cp >> 6));
        r += static_cast<char>(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        r += static_cast<char>(0xE0 | (cp >> 12));
        r += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        r += static_cast<char>(0x80 | (cp & 0x3F));
    } else {
        r += static_cast<char>(0xF0 | (cp >> 18));
        r += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
        r += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
        r += static_cast<char>(0x80 | (cp & 0x3F));
    }
    return r;
}

// Ввод одного символа: берётся первый символ введённой строки
bool inputSymbol(const string& prompt, int& value) {
    while (true) {
        cout << prompt;
        string line;
        if (!getline(cin, line)) { g_eof = true; return false; }
        vector<int> cps = decodeUtf8(line);
        if (cps.empty()) { cout << "Ошибка: пустой ввод. Повторите.\n"; continue; }
        value = cps[0];
        return true;
    }
}

// Свободный ключ для автоматически создаваемых узлов
int nextKey() {
    int key = 1;
    while (isKeyUsed(key)) ++key;
    return key;
}

// Печать списка
void printList(const List& list, const string& title) {
    if (g_quiet) return;
    cout << "\n=== " << title << " ===\n";
    if (isEmpty(list)) {
        cout << "(список пуст)\n";
        return;
    }
    cout << "Поз | Key | Символ | Адрес узла | Адрес следующего\n";
    cout << "-------------------------------------------\n";
    Node* current = list.head;
    for (int position = 1; position <= list.size && current != nullptr;
         ++position) {
        cout << position - 1
                  << " | " << current->key
                  << " | " << symbolText(current->data)
                  << " | " << (void*)current
                  << " | " << (void*)current->next << "\n";
        current = current->next;
    }
    cout << "Размер: " << list.size << "\n";
}

// ---------------------------------------------------------------------------
//  ОПЕРАЦИИ СО СПИСКОМ: вставка / поиск / удаление, "до" и "после",
//  по позиции и по значению. При дубликатах показываются ВСЕ совпадения,
//  цель выбирается по ключу. Позиции для пользователя - с 0.
// ---------------------------------------------------------------------------
namespace lo {

Node* nth(const List& l, int pos) { // pos: 1..size
    if (pos < 1 || pos > l.size) return nullptr;
    Node* cur = l.head;
    for (int i = 1; i < pos; ++i) cur = cur->next;
    return cur;
}

// Пересчитать tail и замкнуть/разомкнуть хвост (работает и для кольцевого списка)
void relink(List& l) {
    if (l.size == 0) { l.head = l.tail = nullptr; return; }
    l.tail = nth(l, l.size);
    l.tail->next = l.circular ? l.head : nullptr;
}

bool insertAt(List& l, int pos, int key, int data) { // 1..size+1
    if (pos < 1 || pos > l.size + 1) {
        std::cout << "Ошибка: позиция должна быть в диапазоне 0.." << l.size << ".\n";
        return false;
    }
    if (!canCreateKey(key)) return false;
    Node* n = new Node{key, data, nullptr};
    if (pos == 1) {
        n->next = l.head;
        l.head = n;
    } else {
        Node* prev = nth(l, pos - 1);
        n->next = prev->next;
        prev->next = n;
    }
    ++l.size;
    registerKey(key);
    relink(l);
    std::cout << "[УСПЕХ] Добавлен: позиция " << pos - 1 << ", Key=" << key
              << ", Символ=" << symbolText(data) << ", адрес " << (void*)n << "\n";
    return true;
}

void removeAt(List& l, int pos) { // 1..size
    Node* v;
    if (pos == 1) {
        v = l.head;
        l.head = (l.size == 1) ? nullptr : v->next;
    } else {
        Node* prev = nth(l, pos - 1);
        v = prev->next;
        prev->next = v->next;
    }
    delete v;
    --l.size;
    relink(l);
}

inline void showNode(const Node* n, int pos, const std::string& title) {
    std::cout << title << ": позиция " << pos - 1 << " | Key: " << n->key
              << " | Символ: " << symbolText(n->data) << " | Адрес: " << (const void*)n
              << " | Следующий: " << (const void*)n->next << "\n";
}

// Позиции всех узлов со значением value (1-based). Возвращает их количество.
int matches(const List& l, int value, int* pos) {
    int cnt = 0;
    Node* cur = l.head;
    for (int p = 1; p <= l.size; ++p, cur = cur->next)
        if (cur->data == value) pos[cnt++] = p;
    return cnt;
}

bool readPos(const List& l, bool allowEnd, int& pos) {
    if (!allowEnd && l.size == 0) {
        std::cout << "Ошибка: список пуст, такой позиции нет.\n";
        return false;
    }
    int hi = allowEnd ? l.size : l.size - 1;
    int p = 0;
    if (!inputInt("Позиция (0.." + std::to_string(hi) + "): ", p)) return false;
    if (p < 0 || p > hi) {
        std::cout << "Ошибка: позиции " << p << " нет (допустимо 0.." << hi << ").\n";
        return false;
    }
    pos = p + 1;
    return true;
}

// Цель по значению: показать все совпадения; при дубликатах ввести ключ нужного
bool pickByValue(const List& l, int& pos) {
    if (l.size == 0) { std::cout << "Ошибка: список пуст.\n"; return false; }
    int value = 0;
    if (!inputSymbol("Символ для поиска цели: ", value)) return false;
    int* m = new int[l.size];
    int cnt = matches(l, value, m);
    bool ok = false;
    if (cnt == 0) {
        std::cout << "Совпадений со значением " << value << " не найдено. Список не изменён.\n";
    } else {
        std::cout << "Найдено совпадений: " << cnt << ".\n";
        for (int i = 0; i < cnt; ++i) showNode(nth(l, m[i]), m[i], "  [" + std::to_string(i + 1) + "]");
        if (cnt == 1) {
            pos = m[0];
            ok = true;
        }
        while (!ok && !g_eof) {
            int key = 0;
            if (!inputInt("Дубликаты! Введите КЛЮЧ нужного элемента (0 — отмена): ", key) || key == 0) break;
            for (int i = 0; i < cnt; ++i)
                if (nth(l, m[i])->key == key) { pos = m[i]; ok = true; break; }
            if (!ok) std::cout << "Ошибка: среди найденных такого ключа нет.\n";
        }
    }
    delete[] m;
    return ok;
}

inline bool inputNode(int& key, int& data, bool (*accept)(int)) {
    if (!inputInt("  Ключ (уникальное целое > 0): ", key)) return false;
    if (!inputSymbol("  Символ: ", data)) return false;
    if (accept && !accept(data)) {
        std::cout << "Ошибка: значение не подходит для этого списка.\n";
        return false;
    }
    return canCreateKey(key);
}

void addAt(List& l, int pos, bool (*accept)(int)) {
    int key = 0, data = 0;
    if (inputNode(key, data, accept) && insertAt(l, pos, key, data)) printList(l, "ОБНОВЛЁННЫЙ СПИСОК");
}

// Удалить узел t+delta (delta: -1 до, 0 сам, +1 после)
void deleteNear(List& l, int t, int delta) {
    int p = t + delta;
    if (p < 1) { std::cout << "[ОШИБКА] Невозможно удалить элемент до HEAD.\n"; return; }
    if (p > l.size) { std::cout << "[ОШИБКА] Невозможно удалить элемент после TAIL.\n"; return; }
    showNode(nth(l, p), p, "Удаляемый элемент");
    removeAt(l, p);
    std::cout << "[УСПЕХ] Элемент удалён.\n";
    printList(l, "ОБНОВЛЁННЫЙ СПИСОК");
}

void searchByValue(const List& l) {
    int value = 0;
    if (!inputSymbol("Символ: ", value)) return;
    int* m = new int[l.size > 0 ? l.size : 1];
    int cnt = matches(l, value, m);
    if (cnt == 0) std::cout << "Совпадений не найдено.\n";
    for (int i = 0; i < cnt; ++i) showNode(nth(l, m[i]), m[i], "Совпадение " + std::to_string(i + 1));
    delete[] m;
}

// Названия операций; в меню нумеруются с любого номера (printOps(first))
const char* const OP_NAMES[16] = {
    "Вывод списка", "Добавить в начало", "Добавить в конец",
    "Вставить по позиции", "Вставить перед позицией", "Вставить после позиции",
    "Вставить перед значением", "Вставить после значения",
    "Найти по позиции", "Найти по значению", "Удалить по позиции",
    "Удалить перед позицией", "Удалить после позиции", "Удалить по значению",
    "Удалить перед значением", "Удалить после значения"};

inline void printOps(int first) {
    for (int i = 0; i < 16; ++i) std::cout << first + i << ". " << OP_NAMES[i] << "\n";
}

// Выполнить операцию c (1..16). accept — необязательная проверка значения
// (например, чётность для списка чётных).
void runOp(List& l, int c, const std::string& name, bool (*accept)(int) = nullptr) {
    int t = 0;
    bool byValue = (c == 7 || c == 8 || c == 14 || c == 15 || c == 16);
    switch (c) {
        case 1: printList(l, name); break;
        case 2: addAt(l, 1, accept); break;
        case 3: addAt(l, l.size + 1, accept); break;
        case 4: if (readPos(l, true, t)) addAt(l, t, accept); break;
        case 5: case 6: case 7: case 8:
            if (byValue ? pickByValue(l, t) : readPos(l, false, t))
                addAt(l, (c == 5 || c == 7) ? t : t + 1, accept);
            break;
        case 9:
            if (readPos(l, false, t)) showNode(nth(l, t), t, "Найден элемент");
            break;
        case 10: searchByValue(l); break;
        case 11: case 12: case 13: case 14: case 15: case 16:
            if (byValue ? pickByValue(l, t) : readPos(l, false, t))
                deleteNear(l, t, (c == 12 || c == 15) ? -1 : (c == 13 || c == 16) ? 1 : 0);
            break;
    }
}

} // namespace lo

// ---------------------------------------------------------------------------
//  ЗАДАЧА: список из символов строки
// ---------------------------------------------------------------------------
bool isLetterA(int cp) { return cp == 'A' || cp == 0x410; } // латинская и русская "А"

void enterString(List& list) {
    cout << "Введите строку: ";
    string line;
    if (!getline(cin, line)) { g_eof = true; return; }
    clearList(list);
    vector<int> cps = decodeUtf8(line);
    for (size_t i = 0; i < cps.size(); ++i) {
        if (!append(list, nextKey(), cps[i])) {
            cout << "Ошибка: не удалось добавить символ, строка обрезана.\n";
            break;
        }
    }
    printList(list, "СПИСОК ИЗ СТРОКИ");
}

// Первая "А" -> добавить такую же "А" в конец; иначе удалить все "А"
void applyRule(List& list) {
    if (isEmpty(list)) {
        cout << "Список пуст: правило применять не к чему.\n";
        return;
    }
    if (isLetterA(list.head->data)) {
        int letter = list.head->data;
        if (append(list, nextKey(), letter)) cout << "Первый символ - А: добавлена ещё одна А в конец.\n";
    } else {
        int removed = 0;
        for (int p = 1; p <= list.size;) {
            if (isLetterA(lo::nth(list, p)->data)) {
                lo::removeAt(list, p);
                ++removed;
            } else {
                ++p;
            }
        }
        cout << "Первый символ - не А: удалено букв А: " << removed << ".\n";
    }
    printList(list, "РЕЗУЛЬТАТ");
}

// ---------------------------------------------------------------------------
//  ГЛАВНОЕ МЕНЮ
// ---------------------------------------------------------------------------
int main() {
    cout << "СПИСОК ИЗ СИМВОЛОВ СТРОКИ (Задание 4)\n";

    List list;
    initList(list);

    while (!g_eof) {
        cout << "\n=== МЕНЮ ===\n";
        cout << "1. Ввести строку (создать список из символов)\n";
        cout << "2. Применить правило (если первая А - добавить А в конец, иначе удалить все А)\n";
        cout << "3. Очистить список\n";
        lo::printOps(4);
        cout << "0. Выход\n";

        int choice = 0;
        if (!inputInt("Выбор: ", choice) || choice == 0) break;

        if (choice == 1) {
            enterString(list);
        } else if (choice == 2) {
            applyRule(list);
        } else if (choice == 3) {
            clearList(list);
            cout << "Список очищен.\n";
        } else if (choice >= 4 && choice <= 19) {
            lo::runOp(list, choice - 3, "СПИСОК");
        } else {
            cout << "Неверный пункт меню.\n";
        }
    }

    clearList(list);
    cout << "Программа завершена.\n";
    return 0;
}
