#include <iostream>
#include <string>

using namespace std;

// ---------------------------------------------------------------------------
//  ГЛОБАЛЬНАЯ ИСТОРИЯ КЛЮЧЕЙ 
// ---------------------------------------------------------------------------
const int MAX_HISTORY = 10000;
const int MAX_KEY_VALUE = 2000000000;
const int MIN_INT_VALUE = -2147483647 - 1;
const int MAX_INT_VALUE = 2147483647;

struct KeyHistory {
    int keys[MAX_HISTORY];
    int count;
};

KeyHistory g_history = {{0}, 0};
bool g_eof = false;
bool g_quiet = false;

bool parseInteger(const string& text, int& value) {
    if (text.empty()) return false;
    size_t i = 0;
    bool negative = false;
    if (text[i] == '+' || text[i] == '-') {
        negative = (text[i] == '-');
        ++i;
    }
    if (i == text.size()) return false;
    long long result = 0;
    for (; i < text.size(); ++i) {
        char c = text[i];
        if (c < '0' || c > '9') return false;
        if (result > 2147483648LL / 10) return false;
        result = result * 10 + (c - '0');
        if (result > 2147483648LL) return false;
    }
    if (negative) result = -result;
    if (result < MIN_INT_VALUE || result > MAX_INT_VALUE) return false;
    value = static_cast<int>(result);
    return true;
}

bool inputInt(const string& prompt, int& value) {
    while (true) {
        if (g_eof) return false;
        cout << prompt;
        string line;
        if (!getline(cin, line)) {
            g_eof = true;
            cout << "\n[Конец ввода]\n";
            return false;
        }
        string text = "";
        for (char c : line) if (!isspace(c)) text += c;
        if (text.empty()) {
            cout << "Ошибка: пустой ввод. Повторите.\n";
            continue;
        }
        if (!parseInteger(text, value)) {
            cout << "Ошибка: это не целое число или число вне диапазона int. "
                      "Повторите.\n";
            continue;
        }
        return true;
    }
}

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

bool canCreateKey(int key) {
    if (key <= 0) {
        cout << "Ошибка: ключ должен быть положительным целым числом.\n";
        return false;
    }
    if (key > MAX_KEY_VALUE) {
        cout << "Ошибка: ключ слишком велик.\n";
        return false;
    }
    if (isKeyUsed(key)) {
        cout << "Ошибка: ключ " << key << " уже использовался. Повторное использование ключей запрещено.\n";
        return false;
    }
    if (g_history.count >= MAX_HISTORY) {
        cout << "Ошибка: история ключей переполнена (" << MAX_HISTORY << "). Создание нового узла невозможно.\n";
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
//  СТРУКТУРЫ ДИНАМИЧЕСКОГО СПИСКА
// ---------------------------------------------------------------------------
struct Node {
    int key;    // уникальный идентификатор
    int data;   // информационное значение
    Node* next; // указатель на следующий узел
};

struct CircularList {
    Node* head;
    Node* tail;
    int size;
    bool circular;
};

void initList(CircularList& list) {
    list.head = nullptr;
    list.tail = nullptr;
    list.size = 0;
    list.circular = true; // список всегда кольцевой
}

bool isEmpty(const CircularList& list) {
    return list.size == 0;
}

string addressToString(const void* pointer) {
    if (pointer == nullptr) return "nullptr";
    unsigned long long value = reinterpret_cast<unsigned long long>(pointer);
    const char digits[] = "0123456789abcdef";
    string result = "0x";
    bool started = false;
    for (int shift = 60; shift >= 0; shift -= 4) {
        int digit = static_cast<int>((value >> shift) & 0xF);
        if (digit != 0 || started || shift == 0) {
            result += digits[digit];
            started = true;
        }
    }
    return result;
}

// Печать разделителя таблицы
void printSeparatorDashes() {
    cout << "-------------------------------------------\n";
}

// Печать всего списка с адресами (формат как в Lab5_Dynamic.cpp)
void printList(const CircularList& list, const string& title) {
    if (g_quiet) return;
    cout << "\n=== " << title << " ===\n";
    if (isEmpty(list)) {
        cout << "(список пуст)\n";
        return;
    }
    cout << "Поз | Key | Data | След.Key | Адрес узла | Адрес следующего\n";
    printSeparatorDashes();
    Node* current = list.head;
    for (int position = 1; position <= list.size && current != nullptr;
         ++position) {
        int nextKey = (current->next != nullptr) ? current->next->key : 0;
        cout << position - 1
                  << " | " << current->key
                  << " | " << current->data
                  << " | " << nextKey
                  << " | " << addressToString(current)
                  << " | " << addressToString(current->next) << "\n";
        current = current->next;
    }
    if (list.circular) {
        cout << "[Кольцевой список: tail->next указывает на head]\n";
    }
    cout << "Размер списка: " << list.size << "\n";
}

// ---------------------------------------------------------------------------
//  ДОБАВЛЕНИЕ ЭЛЕМЕНТОВ
// ---------------------------------------------------------------------------
bool append(CircularList& list, int key, int data) {
    if (!canCreateKey(key)) return false;

    Node* node = new Node;
    if (node == nullptr) {
        cout << "Ошибка: не удалось выделить память под новый узел.\n";
        return false;
    }
    node->key = key;
    node->data = data;
    node->next = nullptr;

    if (list.size == 0) {
        list.head = node;
        list.tail = node;
        node->next = node; // кольцо: указывает на самого себя
    } else {
        list.tail->next = node;
        list.tail = node;
        list.tail->next = list.head; // замкнули кольцо
    }
    ++list.size;
    registerKey(key);
    return true;
}

void clearList(CircularList& list) {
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
//  ВЫВОД СПИСКА (как в задании)
// ---------------------------------------------------------------------------
// ---------------------------------------------------------------------------
//  ОПЕРАЦИИ СО СПИСКОМ: вставка / поиск / удаление, "до" и "после",
//  по позиции и по значению. При дубликатах показываются ВСЕ совпадения,
//  цель выбирается по ключу. Позиции для пользователя - с 0.
// ---------------------------------------------------------------------------
namespace lo {

Node* nth(const CircularList& l, int pos) { // pos: 1..size
    if (pos < 1 || pos > l.size) return nullptr;
    Node* cur = l.head;
    for (int i = 1; i < pos; ++i) cur = cur->next;
    return cur;
}

// Пересчитать tail и замкнуть/разомкнуть хвост (работает и для кольцевого списка)
void relink(CircularList& l) {
    if (l.size == 0) { l.head = l.tail = nullptr; return; }
    l.tail = nth(l, l.size);
    l.tail->next = l.circular ? l.head : nullptr;
}

bool insertAt(CircularList& l, int pos, int key, int data) { // 1..size+1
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
              << ", Data=" << data << ", адрес " << (void*)n << "\n";
    return true;
}

void removeAt(CircularList& l, int pos) { // 1..size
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
              << " | Data: " << n->data << " | Адрес: " << (const void*)n
              << " | Следующий: " << (const void*)n->next << "\n";
}

// Позиции всех узлов со значением value (1-based). Возвращает их количество.
int matches(const CircularList& l, int value, int* pos) {
    int cnt = 0;
    Node* cur = l.head;
    for (int p = 1; p <= l.size; ++p, cur = cur->next)
        if (cur->data == value) pos[cnt++] = p;
    return cnt;
}

bool readPos(const CircularList& l, bool allowEnd, int& pos) {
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
bool pickByValue(const CircularList& l, int& pos) {
    if (l.size == 0) { std::cout << "Ошибка: список пуст.\n"; return false; }
    int value = 0;
    if (!inputInt("Значение для поиска цели: ", value)) return false;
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
    if (!inputInt("  Значение (целое): ", data)) return false;
    if (accept && !accept(data)) {
        std::cout << "Ошибка: значение не подходит для этого списка.\n";
        return false;
    }
    return canCreateKey(key);
}

void addAt(CircularList& l, int pos, bool (*accept)(int)) {
    int key = 0, data = 0;
    if (inputNode(key, data, accept) && insertAt(l, pos, key, data)) printList(l, "ОБНОВЛЁННЫЙ СПИСОК");
}

// Удалить узел t+delta (delta: -1 до, 0 сам, +1 после)
void deleteNear(CircularList& l, int t, int delta) {
    if (delta != 0 && l.size == 1) {
        std::cout << "[ОШИБКА] В списке один элемент: соседа до/после нет.\n";
        return;
    }
    int p = t + delta;
    if (p < 1) p = l.size; // до HEAD в кольце — это TAIL
    if (p > l.size) p = 1; // после TAIL в кольце — это HEAD
    showNode(nth(l, p), p, "Удаляемый элемент");
    removeAt(l, p);
    std::cout << "[УСПЕХ] Элемент удалён.\n";
    printList(l, "ОБНОВЛЁННЫЙ СПИСОК");
}

void searchByValue(const CircularList& l) {
    int value = 0;
    if (!inputInt("Значение: ", value)) return;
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
void runOp(CircularList& l, int c, const std::string& name, bool (*accept)(int) = nullptr) {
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
//  ГЛАВНОЕ МЕНЮ
// ---------------------------------------------------------------------------
int main() {
    CircularList list;
    initList(list);

    cout << "ОДНОСВЯЗНОЙ КОЛЬЦЕВОЙ СПИСОК\n";

    while (true) {
        cout << "\n=== МЕНЮ ===\n";
        cout << "1. Проверить кольцевость\n";
        cout << "2. Очистить список\n";
        lo::printOps(3);
        cout << "0. Выход\n";

        int choice = 0;
        if (!inputInt("Выбор: ", choice)) break;
        if (choice == 0) break;

        if (choice == 1) {
            if (list.size > 0 && list.tail->next == list.head)
                cout << "Список является кольцевым.\n";
            else
                cout << "Список не является кольцевым или пуст.\n";
        } else if (choice == 2) {
            clearList(list);
            cout << "Список очищен.\n";
        } else if (choice >= 3 && choice <= 18) {
            lo::runOp(list, choice - 2, "СПИСОК");
        } else {
            cout << "Неверный пункт меню.\n";
        }
    }

    clearList(list);
    cout << "Программа завершена.\n";
    return 0;
}