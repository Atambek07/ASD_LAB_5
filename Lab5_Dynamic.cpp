/*
 * ============================================================================
 *  ЛАБОТОРНАЯ РАБОТА №5. ОДНОСВЯЗНЫЙ ЛИНЕЙНЫЙ СПИСОК (ДИНАМИЧЕСКИЙ)
 *  Упрощённая версия: без tail и circular, без автотестов.
 * ============================================================================
 *
 *  struct Node { int key; int data; Node *next; }
 *  struct LinkedList { Node *head; int size; }
 *
 *  Глобальные переменные (по методичке):
 *    head - голова списка
 *    pv   - рабочий элемент списка
 *    pred - предыдущий элемент списка
 *    index - порядковый номер искомого элемента
 *    count - количество элементов в списке
 *
 *  Ключи уникальны на протяжении всей работы программы.
 *  Значения data могут повторяться.
 *  Очистка списка не очищает глобальную историю ключей.
 *  Реальные адреса узлов выводятся при добавлении, удалении, поиске и просмотре.
 * ============================================================================
 */

#include <iostream>
#include <string>

using namespace std;

// ---------------------------------------------------------------------------
//  СТРУКТУРЫ
// ---------------------------------------------------------------------------
struct Node {
    int key;    // уникальный идентификатор
    int data;   // информационное значение (может повторяться)
    Node *next; // указатель на следующий узел
};

struct LinkedList {
    Node *head; // первый узел
    int size;   // количество узлов
};

// ---------------------------------------------------------------------------
//  ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ (по методичке)
// ---------------------------------------------------------------------------
Node *head = nullptr;  // голова списка
Node *pv = nullptr;    // рабочий элемент списка
Node *pred = nullptr;  // предыдущий элемент списка
int index = 0;         // порядковый номер искомого элемента
int count = 0;         // количество элементов в списке

// ---------------------------------------------------------------------------
//  ГЛОБАЛЬНАЯ ИСТОРИЯ КЛЮЧЕЙ
//  Ключ попадает сюда при создании узла и НЕ удаляется при удалении/очистке.
// ---------------------------------------------------------------------------
const int MAX_HISTORY = 10000;
const int MAX_KEY_VALUE = 2000000000;
const int MIN_INT_VALUE = -2147483647 - 1;
const int MAX_INT_VALUE = 2147483647;
const long long INT_ABS_LIMIT = 2147483648LL;

struct KeyHistory {
    int keys[MAX_HISTORY];
    int count;
};

KeyHistory g_history = {{0}, 0};
bool g_eof = false;  // признак окончания входного потока

// ---------------------------------------------------------------------------
//  ВСПОМОГАТЕЛЬНЫЙ ВВОД/ВЫВОД
// ---------------------------------------------------------------------------
void printSeparator() {
    cout << "--------------------------------------------------------------------\n";
}

void out(const string& text) {
    cout << text;
}

string trim(const string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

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
        if (result > INT_ABS_LIMIT / 10) return false;
        result = result * 10 + (c - '0');
        if (result > INT_ABS_LIMIT) return false;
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
        string text = trim(line);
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

bool inputKeyData(int& key, int& data) {
    if (!inputInt("  Ключ (уникальное целое > 0): ", key)) return false;
    if (!inputInt("  Значение (целое): ", data)) return false;
    return true;
}

// ---------------------------------------------------------------------------
//  ИСТОРИЯ КЛЮЧЕЙ
// ---------------------------------------------------------------------------
bool isKeyUsed(int key) {
    for (int i = 0; i < g_history.count; ++i) {
        if (g_history.keys[i] == key) return true;
    }
    return false;
}

bool registerKey(int key) {
    if (isKeyUsed(key)) return false;
    if (g_history.count >= MAX_HISTORY) {
        out("История ключей переполнена.\n");
        return false;
    }
    g_history.keys[g_history.count++] = key;
    return true;
}

bool canCreateKey(int key) {
    if (key <= 0) {
        out("Ошибка: ключ должен быть положительным целым числом.\n");
        return false;
    }
    if (key > MAX_KEY_VALUE) {
        out("Ошибка: ключ слишком велик.\n");
        return false;
    }
    if (isKeyUsed(key)) {
        out("Ошибка: ключ " + to_string(key) +
            " уже использовался. Повторное использование ключей запрещено.\n");
        return false;
    }
    if (g_history.count >= MAX_HISTORY) {
        out("Ошибка: история ключей переполнена.\n");
        return false;
    }
    return true;
}

bool inputNewKey(const string& description, int& key) {
    while (!g_eof) {
        if (!inputInt("  Ключ для " + description + ": ", key)) return false;
        if (canCreateKey(key)) return true;
    }
    return false;
}

void printHistory() {
    cout << "\n=== ИСТОРИЯ ИСПОЛЬЗОВАННЫХ КЛЮЧЕЙ ===\n";
    cout << "Всего ключей: " << g_history.count
              << " из " << MAX_HISTORY << "\n";
    if (g_history.count == 0) {
        cout << "(история пуста)\n";
        return;
    }
    for (int i = 0; i < g_history.count; ++i) {
        cout << g_history.keys[i] << " ";
        if ((i + 1) % 10 == 0) cout << "\n";
    }
    if (g_history.count % 10 != 0) cout << "\n";
    cout << "Ключи удалённых элементов остаются в истории до конца работы программы.\n";
}

// ---------------------------------------------------------------------------
//  БАЗОВЫЕ ОПЕРАЦИИ НАД СПИСКОМ
// ---------------------------------------------------------------------------
void initList(LinkedList& list) {
    list.head = nullptr;
    list.size = 0;
    head = nullptr;
    count = 0;
    pv = nullptr;
    pred = nullptr;
    index = 0;
}

bool isEmpty(const LinkedList& list) {
    return list.size == 0;
}

// Внутренняя позиция узла (1..size).
Node* nodeAt(const LinkedList& list, int position) {
    if (position < 1 || position > list.size) return nullptr;
    Node* current = list.head;
    for (int i = 1; i < position && current != nullptr; ++i) {
        current = current->next;
    }
    return current;
}

// Поиск узла по уникальному ключу.
// Глобальные pv, pred, index обновляются.
Node* findByKey(const LinkedList& list, int key) {
    pv = list.head;
    pred = nullptr;
    index = 1;
    while (pv != nullptr) {
        if (pv->key == key) return pv;
        pred = pv;
        pv = pv->next;
        ++index;
    }
    return nullptr;
}

// Позиция узла по ключу (0 — не найден)
int positionByKey(const LinkedList& list, int key) {
    Node* current = list.head;
    for (int i = 1; i <= list.size && current != nullptr; ++i) {
        if (current->key == key) return i;
        current = current->next;
    }
    return 0;
}

// ---------------------------------------------------------------------------
//  ВЫВОД СПИСКА И АДРЕСОВ
// ---------------------------------------------------------------------------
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

void printNodeDetails(Node* node, int position, const string& title) {
    if (node == nullptr) {
        out(title + ": узел отсутствует.\n");
        return;
    }
    out(title + ":\n");
    out("  Позиция: " + to_string(position - 1) + "\n");
    out("  Key: " + to_string(node->key) + "\n");
    out("  Data: " + to_string(node->data) + "\n");
    out("  Адрес узла: " + addressToString(node) + "\n");
    out("  Адрес следующего узла: " + addressToString(node->next) + "\n");
}

void printInsertionDetails(Node* node, Node* previous, int position) {
    out("[УСПЕХ] Элемент успешно добавлен.\n");
    out("  Key: " + to_string(node->key) +
        " | Data: " + to_string(node->data) +
        " | Позиция: " + to_string(position - 1) + "\n");
    out("  Адрес нового узла: " + addressToString(node) + "\n");
    out("  Адрес предыдущего узла: " +
        (previous != nullptr ? addressToString(previous)
                             : string("нет (новый HEAD)")) + "\n");
    out("  Адрес следующего узла: " +
        (node->next != nullptr ? addressToString(node->next)
                               : string("нет (новый TAIL)")) + "\n");
}

void printList(const LinkedList& list, const string& title) {
    cout << "\n=== " << title << " ===\n";
    if (isEmpty(list)) {
        cout << "(список пуст)\n";
        return;
    }
    cout << "Поз | Key | Data | След.Key | Адрес узла | Адрес следующего\n";
    printSeparator();
    Node* current = list.head;
    for (int position = 1; position <= list.size && current != nullptr;
         ++position) {
        cout << position - 1
                  << " | " << current->key
                  << " | " << current->data
                  << " | ";
        if (current->next != nullptr) {
            cout << current->next->key;
        } else {
            cout << "nullptr";
        }
        cout << " | " << addressToString(current)
                  << " | " << addressToString(current->next) << "\n";
        current = current->next;
    }
    cout << "Размер списка: " << list.size << "\n";
}

// ---------------------------------------------------------------------------
//  ДОБАВЛЕНИЕ ЭЛЕМЕНТОВ
// ---------------------------------------------------------------------------
// Вставка нового узла во внутреннюю позицию position (1..size+1).
// Новый элемент занимает указанную позицию, следующие сдвигаются вправо.
// Ключ проверяется на уникальность ДО выделения памяти.
bool addAtPosition(LinkedList& list, int position, int key, int data) {
    if (position < 1 || position > list.size + 1) {
        out("Ошибка: позиция должна быть в диапазоне 0.." +
            to_string(list.size) + ".\n");
        return false;
    }
    if (!canCreateKey(key)) return false;

    Node* node = new Node;
    if (node == nullptr) {
        out("Ошибка: не удалось выделить память под новый узел.\n");
        return false;
    }
    node->key  = key;
    node->data = data;
    node->next = nullptr;

    Node* previous = nullptr;
    if (list.size == 0) {
        node->next = nullptr;
        list.head = node;
    } else if (position == 1) {
        // Вставка в начало (O(1)): меняется только head
        previous = nullptr;
        node->next = list.head;
        list.head = node;
    } else {
        // Вставка после узла position-1
        previous = nodeAt(list, position - 1);
        if (previous == nullptr) {
            delete node;
            out("Ошибка: не найден предыдущий узел. Вставка отменена.\n");
            return false;
        }
        node->next = previous->next;
        previous->next = node;
    }

    ++list.size;
    ++count;
    registerKey(key);
    printInsertionDetails(node, previous, position);
    return true;
}

bool insertAtPosition(LinkedList& list, int position, int key, int data) {
    return addAtPosition(list, position, key, data);
}

// Добавление ДО внутренней позиции (1..size). Перед HEAD разрешено.
bool insertBeforePosition(LinkedList& list, int position, int key, int data) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст, позиция не существует.\n");
        return false;
    }
    if (position < 1 || position > list.size) {
        out("Ошибка: позиция должна быть в диапазоне 0.." +
            to_string(list.size - 1) + ".\n");
        return false;
    }
    return addAtPosition(list, position, key, data);
}

// Добавление ПОСЛЕ внутренней позиции (1..size). После последней — новый TAIL.
bool insertAfterPosition(LinkedList& list, int position, int key, int data) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст, позиция не существует.\n");
        return false;
    }
    if (position < 1 || position > list.size) {
        out("Ошибка: позиция должна быть в диапазоне 0.." +
            to_string(list.size - 1) + ".\n");
        return false;
    }
    return addAtPosition(list, position + 1, key, data);
}

// Добавление в начало списка (O(1))
bool addAtBeginning(LinkedList& list, int key, int data) {
    return addAtPosition(list, 1, key, data);
}

// Добавление в конец списка (O(n), проход до последнего узла, без tail)
bool addAtEnd(LinkedList& list, int key, int data) {
    return addAtPosition(list, list.size + 1, key, data);
}

// Добавление ДО элемента с указанным ключом
bool insertBeforeKey(LinkedList& list, int targetKey, int key, int data) {
    int position = positionByKey(list, targetKey);
    if (position == 0) {
        out("Ошибка: элемент с ключом " + to_string(targetKey) +
            " не найден. Список не изменён.\n");
        return false;
    }
    return addAtPosition(list, position, key, data);
}

// Добавление ПОСЛЕ элемента с указанным ключом
bool insertAfterKey(LinkedList& list, int targetKey, int key, int data) {
    int position = positionByKey(list, targetKey);
    if (position == 0) {
        out("Ошибка: элемент с ключом " + to_string(targetKey) +
            " не найден. Список не изменён.\n");
        return false;
    }
    return addAtPosition(list, position + 1, key, data);
}

bool insertBefore(LinkedList& list, int targetKey, int key, int data) {
    return insertBeforeKey(list, targetKey, key, data);
}

bool insertAfter(LinkedList& list, int targetKey, int key, int data) {
    return insertAfterKey(list, targetKey, key, data);
}

// ---------------------------------------------------------------------------
//  ПОИСК СОВПАДЕНИЙ ПО ЗНАЧЕНИЮ
// ---------------------------------------------------------------------------
struct MatchInfo {
    int key;
    int data;
    int position;
};

int collectMatches(const LinkedList& list, int value, MatchInfo* matches,
                   int capacity) {
    int found = 0;
    Node* current = list.head;
    for (int position = 1; position <= list.size && current != nullptr;
         ++position) {
        if (current->data == value && found < capacity) {
            matches[found].key = current->key;
            matches[found].data = current->data;
            matches[found].position = position;
            ++found;
        }
        current = current->next;
    }
    return found;
}

void printMatches(const LinkedList& list, const MatchInfo* matches, int count) {
    out("Найдено совпадений: " + to_string(count) + ".\n");
    for (int i = 0; i < count; ++i) {
        Node* node = nodeAt(list, matches[i].position);
        out("  [" + to_string(i + 1) + "] Позиция: " +
            to_string(matches[i].position - 1) +
            " | Key: " + to_string(matches[i].key) +
            " | Data: " + to_string(matches[i].data) +
            " | Адрес: " + addressToString(node) + "\n");
    }
}

bool selectMatch(const MatchInfo* matches, int count, bool allowAll,
                 bool& allSelected, int& selectedIndex) {
    allSelected = false;
    selectedIndex = -1;
    while (!g_eof) {
        out("Выберите способ обработки совпадений:\n");
        if (allowAll) {
            out("  1. Обработать ВСЕ совпадения\n");
            out("  2. Выбрать одно совпадение по позиции\n");
            out("  3. Выбрать одно совпадение по ключу\n");
            out("  0. Отмена\n");
        } else {
            out("  1. Использовать ПЕРВОЕ совпадение\n");
            out("  2. Выбрать совпадение по позиции\n");
            out("  3. Выбрать совпадение по ключу\n");
            out("  0. Отмена\n");
        }
        int choice = 0;
        if (!inputInt("  Выбор: ", choice)) return false;
        if (choice == 0) return false;
        if (choice == 1) {
            if (allowAll) allSelected = true;
            else selectedIndex = 0;
            return true;
        }
        if (choice == 2) {
            int position = 0;
            if (!inputInt("  Позиция совпадения (с 0): ", position))
                return false;
            for (int i = 0; i < count; ++i) {
                if (matches[i].position - 1 == position) {
                    selectedIndex = i;
                    return true;
                }
            }
            out("Ошибка: совпадения с такой позицией нет. Повторите выбор.\n");
            continue;
        }
        if (choice == 3) {
            int key = 0;
            if (!inputInt("  Ключ совпадения: ", key)) return false;
            for (int i = 0; i < count; ++i) {
                if (matches[i].key == key) {
                    selectedIndex = i;
                    return true;
                }
            }
            out("Ошибка: совпадения с таким ключом нет. Повторите выбор.\n");
            continue;
        }
        out("Неверный пункт. Повторите выбор.\n");
    }
    return false;
}

bool promptAndInsertAt(LinkedList& list, int position) {
    while (!g_eof) {
        int key = 0;
        int data = 0;
        if (!inputKeyData(key, data)) return false;
        if (!canCreateKey(key)) continue;
        return addAtPosition(list, position, key, data);
    }
    return false;
}

bool insertByValue(LinkedList& list, int targetValue) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст, добавлять по значению некуда.\n");
        return false;
    }
    MatchInfo* matches = new MatchInfo[list.size];
    if (matches == nullptr) {
        out("Ошибка: не хватило памяти для поиска совпадений.\n");
        return false;
    }
    int cnt = collectMatches(list, targetValue, matches, list.size);
    if (cnt == 0) {
        out("Ошибка: элемент со значением " + to_string(targetValue) +
            " не найден. Список не изменён.\n");
        delete[] matches;
        return false;
    }
    printMatches(list, matches, cnt);
    bool allSelected = false;
    int selectedIndex = -1;
    bool chosen = false;
    while (!g_eof) {
        out("Выберите способ вставки:\n");
        out("  1. После ПЕРВОГО совпадения\n");
        out("  2. После ВСЕХ совпадений\n");
        out("  3. Выбрать совпадение по позиции\n");
        out("  4. Выбрать совпадение по ключу\n");
        out("  0. Отмена\n");
        int choice = 0;
        if (!inputInt("  Выбор: ", choice)) {
            delete[] matches;
            return false;
        }
        if (choice == 0) {
            delete[] matches;
            return false;
        }
        if (choice == 1) {
            selectedIndex = 0;
            chosen = true;
            break;
        }
        if (choice == 2) {
            allSelected = true;
            chosen = true;
            break;
        }
        if (choice == 3) {
            int position = 0;
            if (!inputInt("  Позиция совпадения (с 0): ", position)) {
                delete[] matches;
                return false;
            }
            for (int i = 0; i < cnt; ++i) {
                if (matches[i].position - 1 == position) {
                    selectedIndex = i;
                    chosen = true;
                    break;
                }
            }
            if (!chosen) {
                out("Ошибка: совпадения с такой позицией нет. "
                    "Повторите выбор.\n");
                continue;
            }
            break;
        }
        if (choice == 4) {
            int key = 0;
            if (!inputInt("  Ключ совпадения: ", key)) {
                delete[] matches;
                return false;
            }
            for (int i = 0; i < cnt; ++i) {
                if (matches[i].key == key) {
                    selectedIndex = i;
                    chosen = true;
                    break;
                }
            }
            if (!chosen) {
                out("Ошибка: совпадения с таким ключом нет. "
                    "Повторите выбор.\n");
                continue;
            }
            break;
        }
        out("Неверный пункт. Повторите выбор.\n");
    }
    if (!chosen) {
        delete[] matches;
        return false;
    }

    bool result = true;
    if (allSelected) {
        for (int i = 0; i < cnt && !g_eof; ++i) {
            int position = positionByKey(list, matches[i].key);
            if (position == 0) continue;
            if (!promptAndInsertAt(list, position + 1)) {
                result = false;
                break;
            }
        }
    } else {
        int targetKey = matches[selectedIndex].key;
        int position = positionByKey(list, targetKey);
        if (position == 0) {
            out("Ошибка: выбранный элемент исчез. Список не изменён.\n");
            result = false;
        } else {
            result = promptAndInsertAt(list, position + 1);
        }
    }
    delete[] matches;
    return result;
}

bool insertBeforeValue(LinkedList& list, int targetValue) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст, добавлять по значению некуда.\n");
        return false;
    }
    MatchInfo* matches = new MatchInfo[list.size];
    if (matches == nullptr) {
        out("Ошибка: не хватило памяти для поиска совпадений.\n");
        return false;
    }
    int cnt = collectMatches(list, targetValue, matches, list.size);
    if (cnt == 0) {
        out("Ошибка: элемент со значением " + to_string(targetValue) +
            " не найден. Список не изменён.\n");
        delete[] matches;
        return false;
    }
    printMatches(list, matches, cnt);
    bool allSelected = false;
    int selectedIndex = -1;
    if (!selectMatch(matches, cnt, true, allSelected, selectedIndex)) {
        delete[] matches;
        return false;
    }

    bool result = true;
    if (allSelected) {
        for (int i = 0; i < cnt && !g_eof; ++i) {
            int position = positionByKey(list, matches[i].key);
            if (position == 0) continue;
            if (!promptAndInsertAt(list, position)) {
                result = false;
                break;
            }
        }
    } else {
        int position = positionByKey(list, matches[selectedIndex].key);
        if (position == 0) {
            out("Ошибка: выбранный элемент исчез. Список не изменён.\n");
            result = false;
        } else {
            result = promptAndInsertAt(list, position);
        }
    }
    delete[] matches;
    return result;
}

bool insertAfterValue(LinkedList& list, int targetValue) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст, добавлять по значению некуда.\n");
        return false;
    }
    MatchInfo* matches = new MatchInfo[list.size];
    if (matches == nullptr) {
        out("Ошибка: не хватило памяти для поиска совпадений.\n");
        return false;
    }
    int cnt = collectMatches(list, targetValue, matches, list.size);
    if (cnt == 0) {
        out("Ошибка: элемент со значением " + to_string(targetValue) +
            " не найден. Список не изменён.\n");
        delete[] matches;
        return false;
    }
    printMatches(list, matches, cnt);
    bool allSelected = false;
    int selectedIndex = -1;
    if (!selectMatch(matches, cnt, true, allSelected, selectedIndex)) {
        delete[] matches;
        return false;
    }

    bool result = true;
    if (allSelected) {
        for (int i = 0; i < cnt && !g_eof; ++i) {
            int position = positionByKey(list, matches[i].key);
            if (position == 0) continue;
            if (!promptAndInsertAt(list, position + 1)) {
                result = false;
                break;
            }
        }
    } else {
        int position = positionByKey(list, matches[selectedIndex].key);
        if (position == 0) {
            out("Ошибка: выбранный элемент исчез. Список не изменён.\n");
            result = false;
        } else {
            result = promptAndInsertAt(list, position + 1);
        }
    }
    delete[] matches;
    return result;
}

// Пакетная вставка до/после ВСЕХ совпадений
int insertValueAll(LinkedList& list, int value, const int newKeys[],
                   const int newData[], int newCount, bool before) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст, добавлять по значению некуда.\n");
        return -1;
    }
    MatchInfo* matches = new MatchInfo[list.size];
    if (matches == nullptr) {
        out("Ошибка: не хватило памяти для поиска совпадений.\n");
        return -1;
    }
    int cnt = collectMatches(list, value, matches, list.size);
    if (cnt == 0) {
        out("Ошибка: элемент со значением " + to_string(value) +
            " не найден. Список не изменён.\n");
        delete[] matches;
        return -1;
    }
    if (newCount != cnt) {
        out("Ошибка: для пакетной вставки нужно ключей: " +
            to_string(cnt) + ", передано: " +
            to_string(newCount) + ". Список не изменён.\n");
        delete[] matches;
        return -1;
    }
    for (int i = 0; i < newCount; ++i) {
        if (!canCreateKey(newKeys[i])) {
            delete[] matches;
            return -1;
        }
    }
    for (int i = 0; i < newCount; ++i) {
        for (int j = 0; j < i; ++j) {
            if (newKeys[i] == newKeys[j]) {
                out("Ошибка: ключи для пакетной вставки должны быть "
                    "уникальными. Список не изменён.\n");
                delete[] matches;
                return -1;
            }
        }
    }

    int inserted = 0;
    for (int i = 0; i < cnt; ++i) {
        int position = positionByKey(list, matches[i].key);
        if (position == 0) continue;
        int insertPosition = before ? position : position + 1;
        if (!addAtPosition(list, insertPosition, newKeys[i], newData[i])) {
            break;
        }
        ++inserted;
    }
    delete[] matches;
    return inserted;
}

int insertBeforeValueAll(LinkedList& list, int value, const int newKeys[],
                         const int newData[], int newCount) {
    return insertValueAll(list, value, newKeys, newData, newCount, true);
}

int insertAfterValueAll(LinkedList& list, int value, const int newKeys[],
                        const int newData[], int newCount) {
    return insertValueAll(list, value, newKeys, newData, newCount, false);
}

// Копирование узла в хвост другого списка (ключ не регистрируется повторно)
bool appendCopy(LinkedList& destination, int key, int data) {
    if (findByKey(destination, key) != nullptr) {
        return false;
    }
    Node* node = new Node;
    if (node == nullptr) return false;
    node->key  = key;
    node->data = data;
    node->next = nullptr;

    if (destination.size == 0) {
        destination.head = node;
    } else {
        Node* current = destination.head;
        while (current->next != nullptr) {
            current = current->next;
        }
        current->next = node;
    }
    ++destination.size;
    return true;
}

// ---------------------------------------------------------------------------
//  УДАЛЕНИЕ ЭЛЕМЕНТОВ
// ---------------------------------------------------------------------------
bool removeNodeAtPosition(LinkedList& list, int position) {
    if (position < 1 || position > list.size) return false;

    Node* deleted = nullptr;
    if (list.size == 1) {
        deleted = list.head;
        list.head = nullptr;
    } else if (position == 1) {
        deleted = list.head;
        list.head = deleted->next;
    } else {
        Node* previous = nodeAt(list, position - 1);
        if (previous == nullptr || previous->next == nullptr) return false;
        deleted = previous->next;
        previous->next = deleted->next;
    }

    delete deleted;
    --list.size;
    --count;
    if (list.size == 0) {
        list.head = nullptr;
    }
    return true;
}

bool removeNodeByKey(LinkedList& list, int key) {
    int position = positionByKey(list, key);
    if (position == 0) return false;
    return removeNodeAtPosition(list, position);
}

bool deleteAtPosition(LinkedList& list, int position) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст.\n");
        return false;
    }
    if (position < 1 || position > list.size) {
        out("Ошибка: позиция должна быть в диапазоне 0.." +
            to_string(list.size - 1) + ".\n");
        return false;
    }

    Node* victim = nodeAt(list, position);
    if (victim == nullptr) {
        out("Ошибка: удаляемый узел не найден.\n");
        return false;
    }
    int victimKey = victim->key;
    printNodeDetails(victim, position, "Удаляемый элемент");
    if (!removeNodeAtPosition(list, position)) return false;
    out("[УСПЕХ] Элемент успешно удалён (Key=" +
        to_string(victimKey) + ").\n");
    printList(list, "ОБНОВЛЁННЫЙ СПИСОК");
    return true;
}

int deleteByValue(LinkedList& list, int value) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст.\n");
        return 0;
    }
    MatchInfo* matches = new MatchInfo[list.size];
    if (matches == nullptr) {
        out("Ошибка: не хватило памяти для поиска совпадений.\n");
        return 0;
    }
    int cnt = collectMatches(list, value, matches, list.size);
    if (cnt == 0) {
        out("Совпадений со значением " + to_string(value) +
            " не найдено. Список не изменён.\n");
        delete[] matches;
        return 0;
    }
    printMatches(list, matches, cnt);

    int selectedIndex = 0;
    if (cnt > 1) {
        bool selected = false;
        while (!g_eof) {
            int key = 0;
            if (!inputInt("Введите ключ элемента, который нужно удалить: ",
                          key)) {
                break;
            }
            for (int i = 0; i < cnt; ++i) {
                if (matches[i].key == key) {
                    selectedIndex = i;
                    selected = true;
                    break;
                }
            }
            if (selected) break;
            out("Ошибка: такого ключа среди найденных совпадений нет. "
                "Повторите ввод.\n");
        }
        if (!selected) {
            delete[] matches;
            return 0;
        }
    }

    int selectedPosition = matches[selectedIndex].position;
    delete[] matches;
    return deleteAtPosition(list, selectedPosition) ? 1 : 0;
}

bool deleteBeforeKey(LinkedList& list, int targetKey) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст.\n");
        return false;
    }
    int position = positionByKey(list, targetKey);
    if (position == 0) {
        out("Ошибка: элемент с ключом " + to_string(targetKey) +
            " не найден. Список не изменён.\n");
        return false;
    }
    if (position == 1) {
        out("[ОШИБКА] Невозможно удалить элемент до HEAD.\n");
        out("Перед HEAD нет узла. Список не изменён.\n");
        return false;
    }
    Node* victim = nodeAt(list, position - 1);
    if (victim == nullptr) {
        out("[ПРЕДУПРЕЖДЕНИЕ] Перед указанным элементом отсутствует узел.\n");
        return false;
    }
    int victimKey = victim->key;
    printNodeDetails(victim, position - 1,
                     "Удаляемый элемент перед Key=" +
                     to_string(targetKey));
    if (!removeNodeByKey(list, victimKey)) return false;
    out("[УСПЕХ] Элемент успешно удалён.\n");
    printList(list, "ОБНОВЛЁННЫЙ СПИСОК");
    return true;
}

bool deleteAfterKey(LinkedList& list, int targetKey) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст.\n");
        return false;
    }
    int position = positionByKey(list, targetKey);
    if (position == 0) {
        out("Ошибка: элемент с ключом " + to_string(targetKey) +
            " не найден. Список не изменён.\n");
        return false;
    }
    if (position == list.size) {
        out("[ОШИБКА] Невозможно удалить элемент после TAIL.\n");
        out("После TAIL нет узла. Список не изменён.\n");
        return false;
    }
    Node* victim = nodeAt(list, position + 1);
    if (victim == nullptr) {
        out("[ПРЕДУПРЕЖДЕНИЕ] После указанного элемента отсутствует узел.\n");
        return false;
    }
    int victimKey = victim->key;
    printNodeDetails(victim, position + 1,
                     "Удаляемый элемент после Key=" +
                     to_string(targetKey));
    if (!removeNodeByKey(list, victimKey)) return false;
    out("[УСПЕХ] Элемент успешно удалён.\n");
    printList(list, "ОБНОВЛЁННЫЙ СПИСОК");
    return true;
}

bool deleteBefore(LinkedList& list, int targetKey) {
    return deleteBeforeKey(list, targetKey);
}

bool deleteAfter(LinkedList& list, int targetKey) {
    return deleteAfterKey(list, targetKey);
}

bool deleteBeforePosition(LinkedList& list, int position) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст.\n");
        return false;
    }
    if (position < 1 || position > list.size) {
        out("Ошибка: позиция должна быть в диапазоне 0.." +
            to_string(list.size - 1) + ".\n");
        return false;
    }
    if (position == 1) {
        out("[ОШИБКА] Невозможно удалить элемент до HEAD.\n");
        return false;
    }
    return deleteBeforeKey(list, nodeAt(list, position)->key);
}

bool deleteAfterPosition(LinkedList& list, int position) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст.\n");
        return false;
    }
    if (position < 1 || position > list.size) {
        out("Ошибка: позиция должна быть в диапазоне 0.." +
            to_string(list.size - 1) + ".\n");
        return false;
    }
    if (position == list.size) {
        out("[ОШИБКА] Невозможно удалить элемент после TAIL.\n");
        return false;
    }
    return deleteAfterKey(list, nodeAt(list, position)->key);
}

// Пакетное удаление соседей всех совпадений по значению
int deleteValueNeighboursAll(LinkedList& list, int value, bool before) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст.\n");
        return 0;
    }
    MatchInfo* matches = new MatchInfo[list.size];
    if (matches == nullptr) {
        out("Ошибка: не хватило памяти для поиска совпадений.\n");
        return 0;
    }
    int cnt = collectMatches(list, value, matches, list.size);
    if (cnt == 0) {
        out("Совпадений со значением " + to_string(value) +
            " не найдено. Список не изменён.\n");
        delete[] matches;
        return 0;
    }

    int* victims = new int[cnt];
    if (victims == nullptr) {
        out("Ошибка: не хватило памяти для списка удаляемых узлов.\n");
        delete[] matches;
        return 0;
    }
    int victimCount = 0;

    for (int i = 0; i < cnt; ++i) {
        if (before && matches[i].position == 1) {
            out("[ОШИБКА] Невозможно удалить элемент до HEAD "
                "(Key=" + to_string(matches[i].key) + "). Пропущено.\n");
            continue;
        }
        if (!before && matches[i].position == list.size) {
            out("[ОШИБКА] Невозможно удалить элемент после TAIL "
                "(Key=" + to_string(matches[i].key) + "). Пропущено.\n");
            continue;
        }
        int victimPosition = before ? matches[i].position - 1
                                    : matches[i].position + 1;
        Node* victim = nodeAt(list, victimPosition);
        if (victim == nullptr) {
            out("[ПРЕДУПРЕЖДЕНИЕ] У целевого элемента Key=" +
                to_string(matches[i].key) +
                " нет соседа. Операция пропущена.\n");
            continue;
        }
        bool victimIsTarget = false;
        for (int j = 0; j < cnt; ++j) {
            if (matches[j].key == victim->key) {
                victimIsTarget = true;
                break;
            }
        }
        if (victimIsTarget) {
            out("[ПРЕДУПРЕЖДЕНИЕ] Сосед Key=" + to_string(victim->key) +
                " сам является целевым элементом. Удаление пропущено.\n");
            continue;
        }
        bool duplicate = false;
        for (int j = 0; j < victimCount; ++j) {
            if (victims[j] == victim->key) {
                duplicate = true;
                break;
            }
        }
        if (duplicate) {
            out("[ПРЕДУПРЕЖДЕНИЕ] Узел Key=" + to_string(victim->key) +
                " уже выбран для удаления. Повторное удаление исключено.\n");
            continue;
        }
        victims[victimCount++] = victim->key;
    }

    if (victimCount == 0) {
        out("Нет узлов, которые можно удалить. Список не изменён.\n");
        printList(list, "СПИСОК БЕЗ ИЗМЕНЕНИЙ");
        delete[] victims;
        delete[] matches;
        return 0;
    }

    out("Будут удалены узлы " + string(before ? "ПЕРЕД" : "ПОСЛЕ") +
        " всеми совпадениями:\n");
    for (int i = 0; i < victimCount; ++i) {
        int position = positionByKey(list, victims[i]);
        Node* victim = nodeAt(list, position);
        printNodeDetails(victim, position,
                         "  Удаляемый элемент " + to_string(i + 1));
    }
    int removed = 0;
    for (int i = 0; i < victimCount; ++i) {
        if (removeNodeByKey(list, victims[i])) ++removed;
    }
    out("[УСПЕХ] Удалено элементов: " + to_string(removed) + ".\n");
    printList(list, "ОБНОВЛЁННЫЙ СПИСОК");
    delete[] victims;
    delete[] matches;
    return removed;
}

int deleteBeforeValueAll(LinkedList& list, int value) {
    return deleteValueNeighboursAll(list, value, true);
}

int deleteAfterValueAll(LinkedList& list, int value) {
    return deleteValueNeighboursAll(list, value, false);
}

bool deleteBeforeValue(LinkedList& list, int value) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст.\n");
        return false;
    }
    MatchInfo* matches = new MatchInfo[list.size];
    if (matches == nullptr) {
        out("Ошибка: не хватило памяти для поиска совпадений.\n");
        return false;
    }
    int cnt = collectMatches(list, value, matches, list.size);
    if (cnt == 0) {
        out("Совпадений со значением " + to_string(value) +
            " не найдено. Список не изменён.\n");
        delete[] matches;
        return false;
    }
    printMatches(list, matches, cnt);
    bool allSelected = false;
    int selectedIndex = -1;
    if (!selectMatch(matches, cnt, true, allSelected, selectedIndex)) {
        delete[] matches;
        return false;
    }
    bool result = true;
    if (allSelected) {
        delete[] matches;
        return deleteBeforeValueAll(list, value) > 0;
    }
    result = deleteBeforeKey(list, matches[selectedIndex].key);
    delete[] matches;
    return result;
}

bool deleteAfterValue(LinkedList& list, int value) {
    if (isEmpty(list)) {
        out("Ошибка: список пуст.\n");
        return false;
    }
    MatchInfo* matches = new MatchInfo[list.size];
    if (matches == nullptr) {
        out("Ошибка: не хватило памяти для поиска совпадений.\n");
        return false;
    }
    int cnt = collectMatches(list, value, matches, list.size);
    if (cnt == 0) {
        out("Совпадений со значением " + to_string(value) +
            " не найдено. Список не изменён.\n");
        delete[] matches;
        return false;
    }
    printMatches(list, matches, cnt);
    bool allSelected = false;
    int selectedIndex = -1;
    if (!selectMatch(matches, cnt, true, allSelected, selectedIndex)) {
        delete[] matches;
        return false;
    }
    bool result = true;
    if (allSelected) {
        delete[] matches;
        return deleteAfterValueAll(list, value) > 0;
    }
    result = deleteAfterKey(list, matches[selectedIndex].key);
    delete[] matches;
    return result;
}

// ---------------------------------------------------------------------------
//  ПОИСК
// ---------------------------------------------------------------------------
bool searchByKey(const LinkedList& list, int key) {
    if (isEmpty(list)) {
        out("Список пуст.\n");
        return false;
    }
    Node* node = findByKey(list, key);
    if (node == nullptr) {
        out("Элемент с ключом " + to_string(key) + " не найден.\n");
        return false;
    }
    int position = positionByKey(list, key);
    printNodeDetails(node, position, "Найден элемент по ключу");
    return true;
}

bool searchByPosition(const LinkedList& list, int position) {
    if (isEmpty(list)) {
        out("Список пуст.\n");
        return false;
    }
    if (position < 1 || position > list.size) {
        out("Ошибка: позиция должна быть в диапазоне 0.." +
            to_string(list.size - 1) + ".\n");
        return false;
    }
    Node* node = nodeAt(list, position);
    if (node == nullptr) {
        out("Ошибка: узел не найден.\n");
        return false;
    }
    printNodeDetails(node, position, "Найден элемент по позиции");
    return true;
}

int searchByValue(const LinkedList& list, int value) {
    if (isEmpty(list)) {
        out("Список пуст. Совпадений нет.\n");
        return 0;
    }
    int found = 0;
    Node* current = list.head;
    out("Результаты поиска по значению " + to_string(value) + ":\n");
    for (int position = 1; position <= list.size && current != nullptr;
         ++position) {
        if (current->data == value) {
            ++found;
            printNodeDetails(current, position,
                             "  Совпадение " + to_string(found));
        }
        current = current->next;
    }
    if (found == 0) {
        out("Совпадений не найдено.\n");
    } else {
        out("Всего совпадений: " + to_string(found) + ".\n");
    }
    return found;
}

// ---------------------------------------------------------------------------
//  ОЧИСТКА И РАЗРУШЕНИЕ
// ---------------------------------------------------------------------------
void clearList(LinkedList& list) {
    Node* current = list.head;
    while (current != nullptr) {
        Node* next = current->next;
        delete current;
        current = next;
    }
    list.head = nullptr;
    list.size = 0;
    head = nullptr;
    count = 0;
    pv = nullptr;
    pred = nullptr;
    index = 0;
    out("Список очищен. История ключей сохранена.\n");
}

void destroyList(LinkedList& list) {
    clearList(list);
}

// ---------------------------------------------------------------------------
//  ПРОВЕРКА ЦЕЛОСТНОСТИ СПИСКА
// ---------------------------------------------------------------------------
bool checkIntegrity(const LinkedList& list, bool verbose = true) {
    bool ok = true;
    auto fail = [&](const string& message) {
        if (verbose) cout << "[ОШИБКА] " << message << "\n";
        ok = false;
    };

    if (list.size < 0) {
        fail("отрицательный размер списка");
        return false;
    }
    if (list.size == 0) {
        if (list.head != nullptr) fail("head не nullptr при size = 0");
        if (ok && verbose) cout << "[OK] Целостность списка не нарушена.\n";
        return ok;
    }

    if (list.head == nullptr) fail("head равен nullptr при size > 0");
    if (!ok) return false;

    int countNodes = 0;
    Node* current = list.head;
    Node* last = nullptr;
    while (current != nullptr) {
        last = current;
        current = current->next;
        ++countNodes;
        if (countNodes > list.size + 1) break;
    }
    if (countNodes != list.size) fail("size не совпадает с фактическим числом узлов");
    if (last != nullptr && last->next != nullptr) fail("последний узел не указывает на nullptr");
    if (ok && verbose) cout << "[OK] Целостность списка не нарушена.\n";
    return ok;
}

// ---------------------------------------------------------------------------
//  МЕНЮ
// ---------------------------------------------------------------------------
void executeListOperation(LinkedList& list, int choice) {
    int position = 0;
    int target = 0;
    int key = 0;
    int data = 0;
    switch (choice) {
    case 1:
        if (!inputKeyData(key, data))
            return;
        addAtPosition(list, 1, key, data);
        break;
    case 2:
        if (!inputKeyData(key, data))
            return;
        addAtPosition(list, list.size + 1, key, data);
        break;
    case 3:
        if (!inputInt("Позиция (0.." + to_string(list.size) + "): ",
                      position))
            return;
        if (position < 0 || position > list.size) {
            cout << "Ошибка: позиции " << position << " нет (допустимо 0.."
                 << list.size << ").\n";
            break;
        }
        if (!inputKeyData(key, data))
            return;
        insertAtPosition(list, position + 1, key, data);
        break;
    case 4:
    case 5:
        if (isEmpty(list)) {
            cout << "Ошибка: список пуст, такой позиции нет.\n";
            break;
        }
        if (!inputInt("Позиция (0.." + to_string(list.size - 1) + "): ",
                      position))
            return;
        if (position < 0 || position >= list.size) {
            cout << "Ошибка: позиции " << position << " нет (допустимо 0.."
                 << list.size - 1 << ").\n";
            break;
        }
        if (!inputKeyData(key, data))
            return;
        if (choice == 4) {
            insertBeforePosition(list, position + 1, key, data);
        } else {
            insertAfterPosition(list, position + 1, key, data);
        }
        break;
    case 6:
    case 7:
        if (!inputInt("Значение для поиска цели: ", target))
            return;
        if (choice == 6)
            insertBeforeValue(list, target);
        else
            insertAfterValue(list, target);
        break;
    case 8:
        if (isEmpty(list)) {
            cout << "Ошибка: список пуст, такой позиции нет.\n";
            break;
        }
        if (!inputInt("Позиция (0.." + to_string(list.size - 1) + "): ",
                      position))
            return;
        if (position < 0 || position >= list.size) {
            cout << "Ошибка: позиции " << position << " нет (допустимо 0.."
                 << list.size - 1 << ").\n";
            break;
        }
        searchByPosition(list, position + 1);
        break;
    case 9:
        if (!inputInt("Значение: ", target))
            return;
        searchByValue(list, target);
        break;
    case 10:
        if (isEmpty(list)) {
            cout << "Ошибка: список пуст, такой позиции нет.\n";
            break;
        }
        if (!inputInt("Позиция (0.." + to_string(list.size - 1) + "): ",
                      position))
            return;
        if (position < 0 || position >= list.size) {
            cout << "Ошибка: позиции " << position << " нет (допустимо 0.."
                 << list.size - 1 << ").\n";
            break;
        }
        deleteAtPosition(list, position + 1);
        break;
    case 11:
        if (isEmpty(list)) {
            cout << "Ошибка: список пуст, такой позиции нет.\n";
            break;
        }
        if (!inputInt("Позиция (0.." + to_string(list.size - 1) + "): ",
                      position))
            return;
        if (position < 0 || position >= list.size) {
            cout << "Ошибка: позиции " << position << " нет (допустимо 0.."
                 << list.size - 1 << ").\n";
            break;
        }
        deleteBeforePosition(list, position + 1);
        break;
    case 12:
        if (isEmpty(list)) {
            cout << "Ошибка: список пуст, такой позиции нет.\n";
            break;
        }
        if (!inputInt("Позиция (0.." + to_string(list.size - 1) + "): ",
                      position))
            return;
        if (position < 0 || position >= list.size) {
            cout << "Ошибка: позиции " << position << " нет (допустимо 0.."
                 << list.size - 1 << ").\n";
            break;
        }
        deleteAfterPosition(list, position + 1);
        break;
    case 13:
        if (!inputInt("Значение для удаления: ", target))
            return;
        deleteByValue(list, target);
        break;
    case 14:
        if (!inputInt("Значение для поиска цели: ", target))
            return;
        deleteBeforeValue(list, target);
        break;
    case 15:
        if (!inputInt("Значение для поиска цели: ", target))
            return;
        deleteAfterValue(list, target);
        break;
    default:
        cout << "Неверный пункт меню.\n";
    }
}

void menuClear(LinkedList& list) {
    if (isEmpty(list)) {
        cout << "Список уже пуст.\n";
        return;
    }
    int confirm = 0;
    if (!inputInt("Очистить список? Ключи останутся в истории. (1-да, 0-нет): ",
                  confirm))
        return;
    if (confirm == 1) {
        clearList(list);
    } else {
        cout << "Очистка отменена.\n";
    }
}

void printMainMenu(const LinkedList& list) {
    cout << "\n====================================================================\n";
    cout << " ЛАБОРАТОРНАЯ РАБОТА №5. ОДНОСВЯЗНЫЙ СПИСОК (ДИНАМИЧЕСКИЙ)\n";
    cout << " Элементов: " << list.size << "\n";
    cout << "====================================================================\n";
    cout << " 1. Вывод списка\n";
    cout << " 2. Добавить в начало\n";
    cout << " 3. Добавить в конец\n";
    cout << " 4. Вставить по указанной позиции\n";
    cout << " 5. Вставить перед указанной позицией\n";
    cout << " 6. Вставить после указанной позиции\n";
    cout << " 7. Вставить перед заданным значением\n";
    cout << " 8. Вставить после заданного значения\n";
    cout << " 9. Найти элемент по позиции\n";
    cout << "10. Найти элемент по значению\n";
    cout << "11. Удалить элемент по позиции\n";
    cout << "12. Удалить перед указанной позицией\n";
    cout << "13. Удалить после указанной позиции\n";
    cout << "14. Удалить элемент по значению\n";
    cout << "15. Удалить перед заданным значением\n";
    cout << "16. Удалить после заданного значения\n";
    cout << "17. Очистить список\n";
    cout << " 0. Выход\n";
}

// ---------------------------------------------------------------------------
//  ГЛАВНАЯ ФУНКЦИЯ
// ---------------------------------------------------------------------------
int main() {
    LinkedList mainList;
    initList(mainList);

    cout << "Добро пожаловать в лабораторную работу №5 (динамический список).\n";
    cout << "Ключи уникальны на протяжении всей работы программы.\n";

    while (!g_eof) {
        printMainMenu(mainList);
        int choice = 0;
        if (!inputInt("Выбор: ", choice)) break;
        switch (choice) {
            case 1: printList(mainList, "ОСНОВНОЙ СПИСОК"); break;
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
            case 12:
            case 13:
            case 14:
            case 15:
            case 16:
                executeListOperation(mainList, choice - 1);
                break;
            case 17: menuClear(mainList); break;
            case 0:
                cout << "Выход из программы.\n";
                g_eof = true;
                break;
            default:
                cout << "Неверный пункт меню. Повторите ввод.\n";
        }
    }

    destroyList(mainList);
    cout << "Программа завершена. Память списка освобождена.\n";
    return 0;
}
