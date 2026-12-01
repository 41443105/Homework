#include <iostream>
#include <cmath>

using namespace std;

// 前置宣告
template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class Polynomial;

// ============================================================================
// 階段 1：template <class T> class ChainNode
// ============================================================================
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    // 開放給所有型別的 Polynomial 與輸入運算子存取
    template <class U> friend class Polynomial;
    template <class U> friend istream& operator>>(istream& is, Polynomial<U>& x);
private:
    T data;
    ChainNode<T>* link;
public:
    ChainNode(T element = T(), ChainNode<T>* next = nullptr)
        : data(element), link(next) {}
};

// ============================================================================
// 階段 3：template <class T> class ChainIterator
// ============================================================================
template <class T>
class ChainIterator {
    friend class Chain<T>;
    template <class U> friend class Polynomial;
private:
    ChainNode<T>* current;
public:
    ChainIterator(ChainNode<T>* startNode = nullptr) : current(startNode) {}

    T& operator*() const { return current->data; }
    T* operator->() const { return &current->data; }

    ChainIterator& operator++() {
        if (current) current = current->link;
        return *this;
    }
    ChainIterator operator++(int) {
        ChainIterator old = *this;
        if (current) current = current->link;
        return old;
    }

    bool operator==(const ChainIterator& right) const { return current == right.current; }
    bool operator!=(const ChainIterator& right) const { return current != right.current; }
};

// ============================================================================
// 階段 2 & 5：template <class T> class Chain (含 Available-Space List)
// ============================================================================
template <class T>
class Chain {
    // 開放給所有型別的 Polynomial 與輸入運算子存取
    template <class U> friend class Polynomial;
    template <class U> friend istream& operator>>(istream& is, Polynomial<U>& x);
public:
    typedef ChainIterator<T> iterator;

private:
    ChainNode<T>* header;    // 首節點 (Header Node)
    static ChainNode<T>* av; // 階段 5：Available-Space List 回收池

public:
    static ChainNode<T>* GetNode(const T& element = T(), ChainNode<T>* next = nullptr) {
        ChainNode<T>* x;
        if (av != nullptr) {
            x = av;
            av = av->link;
            x->data = element;
            x->link = next;
        }
        else {
            x = new ChainNode<T>(element, next);
        }
        return x;
    }

    void ReturnCircularList() {
        if (header == nullptr) return;
        ChainNode<T>* last = header;
        while (last->link != header) {
            last = last->link;
        }
        last->link = av;
        av = header;
        header = nullptr;
    }

    Chain() {
        header = GetNode();
        header->link = header;
    }

    ~Chain() {
        ReturnCircularList();
    }

    iterator Begin() const { return iterator(header->link); }
    iterator End() const { return iterator(header); }

    void InsertBack(const T& element) {
        ChainNode<T>* last = header;
        while (last->link != header) {
            last = last->link;
        }
        ChainNode<T>* newNode = GetNode(element, header);
        last->link = newNode;
    }
};

template <class T>
ChainNode<T>* Chain<T>::av = nullptr;

// ============================================================================
// 多項式單項結構 Term (coef, exp)
// ============================================================================
template <class T>
struct Term {
    T coef;
    int exp;
    Term(T c = 0, int e = 0) : coef(c), exp(e) {}
};

// ============================================================================
// 階段 4：template <class T> class Polynomial
// ============================================================================
template <class T>
class Polynomial {
private:
    Chain<Term<T>> poly;

public:
    Polynomial() {
        poly.header->data.exp = -1;
    }

    Polynomial(const Polynomial<T>& a) {
        poly.header->data.exp = -1;
        for (auto it = a.poly.Begin(); it != a.poly.End(); ++it) {
            poly.InsertBack(*it);
        }
    }

    const Polynomial<T>& operator=(const Polynomial<T>& a) {
        if (this != &a) {
            poly.ReturnCircularList();
            poly.header = Chain<Term<T>>::GetNode(Term<T>(0, -1));
            poly.header->link = poly.header;
            for (auto it = a.poly.Begin(); it != a.poly.End(); ++it) {
                poly.InsertBack(*it);
            }
        }
        return *this;
    }

    ~Polynomial() {}
    // 清空串列並重新建立 exp = -1 的首節點
    void Clear() {
        poly.ReturnCircularList();
        poly.header = Chain<Term<T>>::GetNode(Term<T>(0, -1));
        poly.header->link = poly.header;
    }

    friend istream& operator>>(istream& is, Polynomial<T>& x) {
        int n;
        if (!(is >> n)) return is;

        x.Clear();

        for (int i = 0; i < n; ++i) {
            T c;
            int e;
            is >> c >> e;
            if (e < 0) {
                cout << "[輸入錯誤] 指數不能為負數 (" << e << ")，該項不予加入！" << endl;
                continue;
            }
            if (c != 0) {
                x.NewTerm(c, e);
            }
        }
        return is;
    }

    friend ostream& operator<<(ostream& os, const Polynomial<T>& x) {
        auto it = x.poly.Begin();
        if (it == x.poly.End()) {
            os << "0";
            return os;
        }
        bool first = true;
        for (; it != x.poly.End(); ++it) {
            T c = it->coef;
            int e = it->exp;
            if (!first && c > 0) os << " + ";
            else if (!first && c < 0) { os << " - "; c = -c; }
            else if (first && c < 0) { os << "-"; c = -c; }

            if (e == 0) os << c;
            else if (e == 1) {
                if (c == 1) os << "x";
                else os << c << "x";
            }
            else {
                if (c == 1) os << "x^" << e;
                else os << c << "x^" << e;
            }
            first = false;
        }
        return os;
    }

    void NewTerm(T coef, int exp) {
        if (coef == 0 || exp < 0) return;
        ChainNode<Term<T>>* prev = poly.header;
        ChainNode<Term<T>>* curr = poly.header->link;

        while (curr != poly.header && curr->data.exp > exp) {
            prev = curr;
            curr = curr->link;
        }

        if (curr != poly.header && curr->data.exp == exp) {
            curr->data.coef += coef;
            if (curr->data.coef == 0) {
                prev->link = curr->link;
                curr->link = Chain<Term<T>>::av;
                Chain<Term<T>>::av = curr;
            }
        }
        else {
            ChainNode<Term<T>>* newNode = Chain<Term<T>>::GetNode(Term<T>(coef, exp), curr);
            prev->link = newNode;
        }
    }

    Polynomial<T> operator+(const Polynomial<T>& b) const {
        Polynomial<T> c;
        auto aIt = poly.Begin();
        auto bIt = b.poly.Begin();

        while (aIt != poly.End() || bIt != b.poly.End()) {
            if (aIt->exp == bIt->exp) {
                T sum = aIt->coef + bIt->coef;
                if (sum != 0) c.poly.InsertBack(Term<T>(sum, aIt->exp));
                ++aIt;
                ++bIt;
            }
            else if (aIt->exp < bIt->exp) {
                c.poly.InsertBack(*bIt);
                ++bIt;
            }
            else {
                c.poly.InsertBack(*aIt);
                ++aIt;
            }
        }
        return c;
    }

    Polynomial<T> operator-(const Polynomial<T>& b) const {
        Polynomial<T> c;
        auto aIt = poly.Begin();
        auto bIt = b.poly.Begin();

        while (aIt != poly.End() || bIt != b.poly.End()) {
            if (aIt->exp == bIt->exp) {
                T diff = aIt->coef - bIt->coef;
                if (diff != 0) c.poly.InsertBack(Term<T>(diff, aIt->exp));
                ++aIt;
                ++bIt;
            }
            else if (aIt->exp < bIt->exp) {
                c.poly.InsertBack(Term<T>(-bIt->coef, bIt->exp));
                ++bIt;
            }
            else {
                c.poly.InsertBack(*aIt);
                ++aIt;
            }
        }
        return c;
    }

    Polynomial<T> operator*(const Polynomial<T>& b) const {
        Polynomial<T> c;
        for (auto aIt = poly.Begin(); aIt != poly.End(); ++aIt) {
            Polynomial<T> temp;
            for (auto bIt = b.poly.Begin(); bIt != b.poly.End(); ++bIt) {
                temp.poly.InsertBack(Term<T>(aIt->coef * bIt->coef, aIt->exp + bIt->exp));
            }
            c = c + temp;
        }
        return c;
    }

    float Evaluate(float x) const {
        float result = 0.0f;
        for (auto it = poly.Begin(); it != poly.End(); ++it) {
            result += static_cast<float>(it->coef * pow(x, it->exp));
        }
        return result;
    }
};

int main() {
    Polynomial<int> p1, p2;
    int choice;

    while (true) {
        cout << "\n==========================================" << endl;
        cout << "   多項式 (環狀鏈結串列版) 功能測試選單   " << endl;
        cout << "==========================================" << endl;
        cout << "目前 P1(x) = " << p1 << endl;
        cout << "目前 P2(x) = " << p2 << endl;
        cout << "------------------------------------------" << endl;
        cout << "1. 輸入 / 重新設定 多項式 P1 與 P2" << endl;
        cout << "2. 計算多項式加法 (P1 + P2)" << endl;
        cout << "3. 計算多項式減法 (P1 - P2)" << endl;
        cout << "4. 計算多項式乘法 (P1 * P2)" << endl;
        cout << "5. 代入 x 值求值 (Evaluate)" << endl;
        cout << "6. 測試深層複製 (Copy Constructor 與 =)" << endl;
        cout << "0. 離開程式" << endl;
        cout << "------------------------------------------" << endl;
        cout << "請輸入功能編號 (0-6): ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(1000, '\n');
            cout << "[輸入錯誤] 請輸入 0 到 6 之間的數字！" << endl;
            continue;
        }

        if (choice == 0) {
            cout << "程式結束，感謝使用！" << endl;
            break;
        }

        switch (choice) {
        case 1: {
            cout << "\n請輸入多項式 1 (項數 係數1 指數1 係數2 指數2...):" << endl;
            cin >> p1;
            cout << "請輸入多項式 2 (項數 係數1 指數1 係數2 指數2...):" << endl;
            cin >> p2;
            cout << ">> 設定完成！" << endl;
            break;
        }
        case 2: {
            cout << "\n[加法結果] P1 + P2 = " << (p1 + p2) << endl;
            break;
        }
        case 3: {
            cout << "\n[減法結果] P1 - P2 = " << (p1 - p2) << endl;
            break;
        }
        case 4: {
            cout << "\n[乘法結果] P1 * P2 = " << (p1 * p2) << endl;
            break;
        }
        case 5: {
            float x;
            cout << "\n請輸入要帶入的 x 值: ";
            cin >> x;
            cout << "P1(" << x << ") = " << p1.Evaluate(x) << endl;
            cout << "P2(" << x << ") = " << p2.Evaluate(x) << endl;
            break;
        }
        case 6: {
            Polynomial<int> p3(p1);
            Polynomial<int> p4;
            p4 = p2;
            cout << "\n[深層複製測試]" << endl;
            cout << "複製建構子 P3(P1) = " << p3 << endl;
            cout << "賦值運算子 P4 = P2 = " << p4 << endl;
            break;
        }
        default: {
            cout << "\n[錯誤] 無效的選項，請重新輸入 0-6！" << endl;
            break;
        }
        }
    }

    return 0;
}
