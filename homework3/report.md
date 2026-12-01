# 41443105
## 四資工二甲 鄭品均
## Homework 3 作業 Polynomial (Circular Linked Lists)
## 解題說明
- 本題要實作以 **帶首節點的環狀鏈結串列（Circular Linked Lists with Header Nodes)** 為底層結構的多項式抽象資料型態（Polynomial ADT）。
- 相較於作業二的連續動態陣列，本次改以節點串接與 `template <class T>` 泛型模板實作，支援整數係數多項式的加法（`+`）、減法（`-`）、乘法（`*`）、代入求值（`Evaluate`），以及標準輸入輸出串流運算子多載（`>>` 與 `<<`）。
- 多項式以降冪形式表示為各非零項之集合：
  
  <div align="center">$$p(x) = a_0 x^{e_0} + a_1 x^{e_1} + \dots + a_n x^{e_n}$$</div>

> 其中 $a_i$ 為非零係數（本題預設 `int`）， $e_i$ 為非負整數指數（`int`，且 $e_0 > e_1 > \dots > e_n \ge 0$），`n`為項數。

- 輸入格式為 `n, a1, e1, a2, e2, ...`，程式需能正確處理
  
  1. 亂序輸入
  2. 同類項合併
  3. 負指數防呆
  4. 記憶體回收

### 需求
- 依序實作 `ChainNode`、`Chain`、`ChainIterator` 與 `Polynomial` 四大泛型類別，並實作 **Available-Space List（加分項）** 提升動態節點配置效率。
- 支援多項式輸入輸出多載（`>>` 與 `<<`），並格式化輸出正負號、一次項、常數項與純零多項式。
- 實作複製建構子、賦值運算子（`=`）與解構子（將整條串列歸還至 `av` 回收池）。
- 支援多項式加法（`+`）、減法（`-`）、乘法（`*`）與代入求值（`Evaluate(float x)`）。

### 解題策略
---
 ![帶首節點的多項是環狀鏈結串列示意圖](abc.jpg)
- 五階段分層模板設計
    - `ChainNode<T>`：封裝節點資料 `data` 與後繼指標 `link`。
    - `Chain<T>`：管理帶首節點（`header`）的單向環狀串列與靜態可用空間串列（`av`）。
    - `ChainIterator<T>`：封裝指標走訪操作（`*`、`->`、`++`、`==`、`!=`），使高層運算無需直接操作裸指標。
    - `Polynomial<T>`：內部維護 `Chain<Term<T>>`，專注於多項式代數邏輯。
    - `Available-Space List（av 回收池）`：於 `Chain<T>` 中擴充靜態可用空間串列 `av`，使銷毀的節點免除系統 `delete` 開銷並重複利用。
   ![五階段分層模板設計示意圖](wow.jpg)
---
- Header Node 哨兵機制（`exp = -1`）
    - 初始化時建立首節點並將其指數設為 `-1`（`header->data.exp = -1`），尾端節點指回 `header`。
    - 執行加法或減法雙迭代器比對時，任一方繞回 `header` 即遇到 `-1`（必小於任何非負指數），迴圈無需額外判斷 `nullptr` 或撰寫收尾迴圈即可自然終止。
   ![Header Node 哨兵機制示意圖](ooh.jpg)
---
- Available-Space List 回收機制（加分項）
    - 透過靜態指標 `av` 維護閒置節點串列。配置節點（`GetNode`）時優先從 `av` 取出舊節點；解構或清空多項式（`ReturnCircularList`）時，僅需將串列尾端接上原 `av` 並更新 `av = header`，即可完成整條串列的資源回收。
    ![Available-Space List示意圖](cdb.jpg)
---
- 插入防呆機制（NewTerm）
    - 攔截負數指數（`exp < 0`）並顯示錯誤提示；自動維持嚴格降冪排序、合併重複指數項，若係數相消為 `0` 則即時移除節點並推入 `av` 回收池。
  ![插入防呆機制示意圖](okok.jpg)

---
## 程式實作

### IDE:
Microsoft Visual Studio Code C/C++
> 檔案名稱: PolynomialADT.cpp
```cpp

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
```
## 效能分析
### 符號定義
    
 - $m$：主動呼叫運算的多項式（`*this`）身上有幾項。
 - $n$：當成參數傳入的多項式（`b`）有幾項，或是鍵盤一次輸入的總項數。
 - $k$：單一多項式在某個當下內部串列已經存了多少項。
    
#### 各成員函式與運算子複雜度彙整表
| 函式 / 運算子 | 時間複雜度 | 空間複雜度 | 演算法行為與空間配置說明 |
| :--- | :--- | :--- | :--- |
| **`Polynomial()`**<br>(預設建構子) | $O(1)$ | $O(1)$ | 向 `GetNode` 取得單一首節點（`header`），設指數為 `-1` 並指向自己。 |
| **`~Polynomial()`**<br>(解構子) | $O(k)$ | $O(1)$ | 呼叫 `ReturnCircularList()` 尋訪至尾端節點，並整條掛回 `av` 回收池。 |
| **`Polynomial(const &)`**<br>(複製建構子) | $O(k^2)$ | $O(k)$ | 走訪來源串列 $k$ 項並呼叫 `InsertBack` 逐一複製（若維護 `last` 指標可降至 $O(k)$）。 |
| **`operator=`**<br>(賦值運算子) | $O(k^2)$ | $O(k)$ | 先將自身舊節點歸還 `av` 回收池，再深層複製來源串列之 $k$ 個項目。 |
| **`NewTerm`**<br>(有序插入新項) | $O(k)$ | $O(1)$ | 走訪尋找降冪插入點與合併同類項需 $O(k)$；配置/釋放節點僅需修改指標 $O(1)$，無陣列搬移開銷。 |
| **`operator+`**<br>(多項式加法) | $O((m + n)^2)$ | $O(m + n)$ | 雙迭代器線性比對需 $O(m+n)$，每次透過 `InsertBack` 附加至結果串列（若維護尾指標整體為 $O(m+n)$）。 |
| **`operator-`**<br>(多項式減法) | $O((m + n)^2)$ | $O(m + n)$ | 邏輯同加法，遇同次項係數相減為 0 則自動略過；額外空間最多 $m + n$ 項。 |
| **`operator*`**<br>(多項式乘法) | $O(m^3 n^2)$ | $O(m \cdot n)$ | 雙重迴圈逐項相乘產生暫存多項式並以 `operator+` 累加；乘積最多包含 $m \times n$ 項。 |
| **`Evaluate`**<br>(代入求值) | $O(m)$ | $O(1)$ | 透過 `ChainIterator` 從 `Begin()` 循序走訪至 `End()` 計算冪次累加。 |
| **`operator>>`**<br>(串流輸入) | $O(n^2)$ | $O(n)$ | 讀入 $n$ 項並逐項呼叫 `NewTerm` 進行降冪排序與同類項合併。 |
| **`operator<<`**<br>(串流輸出) | $O(m)$ | $O(1)$ | 單層迭代器迴圈走訪 $m$ 個非零項進行格式化字串輸出。 |

## 測試與驗證
### 終端機執行結果
```shell
$ g++ PolynomialADT.cpp -o PolynomialADT.exe
$ .\PolynomialADT.exe

==========================================
   多項式 (環狀鏈結串列版) 功能測試選單   
==========================================
目前 P1(x) = 0
目前 P2(x) = 0
------------------------------------------
1. 輸入 / 重新設定 多項式 P1 與 P2
2. 計算多項式加法 (P1 + P2)
3. 計算多項式減法 (P1 - P2)
4. 計算多項式乘法 (P1 * P2)
5. 代入 x 值求值 (Evaluate)
6. 測試深層複製 (Copy Constructor 與 =)
0. 離開程式
------------------------------------------
請輸入功能編號 (0-6): 1

請輸入多項式 1 (項數 係數1 指數1 係數2 指數2...):
3 1 0 3 2 2 1
請輸入多項式 2 (項數 係數1 指數1 係數2 指數2...):
4 3 2 9 -2 -4 1 5 0
[輸入錯誤] 指數不能為負數 (-2)，該項不予加入！
>> 設定完成！

==========================================
   多項式 (環狀鏈結串列版) 功能測試選單   
==========================================
目前 P1(x) = 3x^2 + 2x + 1
目前 P2(x) = 3x^2 - 4x + 5
------------------------------------------
1. 輸入 / 重新設定 多項式 P1 與 P2
2. 計算多項式加法 (P1 + P2)
3. 計算多項式減法 (P1 - P2)
4. 計算多項式乘法 (P1 * P2)
5. 代入 x 值求值 (Evaluate)
6. 測試深層複製 (Copy Constructor 與 =)
0. 離開程式
------------------------------------------
請輸入功能編號 (0-6): 2

[加法結果] P1 + P2 = 6x^2 - 2x + 6

請輸入功能編號 (0-6): 3

[減法結果] P1 - P2 = 6x - 4

請輸入功能編號 (0-6): 4

[乘法結果] P1 * P2 = 9x^4 - 6x^3 + 10x^2 + 6x + 5

請輸入功能編號 (0-6): 5

請輸入要帶入的 x 值: 2
P1(2) = 17
P2(2) = 9

請輸入功能編號 (0-6): 6

[深層複製測試]
複製建構子 P3(P1) = 3x^2 + 2x + 1
賦值運算子 P4 = P2 = 3x^2 - 4x + 5

請輸入功能編號 (0-6): 0
程式結束，感謝使用！
```

## 申論及開發報告
### 1. 資料結構選用原因與效益分析

在作業二中，多項式以連續動態陣列（`Term* termArray`）作為底層儲存結構。此設計具備良好的快取區域性（Cache Locality），對於循序走訪與求值運算具有較佳效能。然而當系統需要插入新項、刪除係數為 0 的項目或進行同類項合併時，必須搬移後方所有元素；當陣列容量不足時，還需重新配置更大的記憶體空間並複製原有資料，造成額外成本。

因此這次作業改採帶首節點之環狀鏈結串列（Circular Linked Lists with Header Node）作為多項式的內部表示法，具備以下優勢：

- **插入與刪除效率高**：
  - 新增項目或移除係數為 0 的節點時，只需修改相鄰節點之鏈結關係，不需進行陣列元素搬移，大幅降低資料調整成本。

- **動態擴充能力佳**：
  - 節點依需求動態配置，不需事先預估容量，也不需執行整體擴容與資料複製。

- **環狀哨兵機制簡化邊界條件**：
  - 利用 Header Node 搭配 `exp = -1` 作為哨兵節點，使加減法與串列走訪皆能以統一方式處理終止條件，降低程式邏輯複雜度並減少空指標錯誤發生的可能性。

- **符合稀疏多項式特性**：
  - 系統僅儲存實際存在的非零項，避免配置大量無意義的零係數空間，提高記憶體利用率。

---

### 2. C++ 記憶體管理與 Available-Space List

本次實作除了遵循 C++ 動態記憶體管理原則外，亦結合課本 Section 4.5 所介紹之 Available-Space List（可用空間串列）機制，以提升節點配置與回收效率。

#### Available-Space List 回收池

系統於 `Chain<T>` 類別中維護一條靜態回收串列：

```cpp
static ChainNode<T>* av;
```

作為所有閒置節點的集中管理區。

傳統鏈結串列於節點釋放時通常直接呼叫 `delete` 將記憶體歸還作業系統，而當系統頻繁建立與銷毀節點時，將產生大量動態配置與釋放成本。尤其在多項式乘法運算中，會產生大量暫時性節點與中間結果，若完全依賴 `new` 與 `delete`，效能容易受到影響。

因此本系統於節點不再使用時，透過：

```cpp
ReturnCircularList()
```

將整條串列掛回 Available-Space List；當需要新節點時，再透過：

```cpp
GetNode()
```

優先從回收池取得節點並重新利用。此設計能有效降低記憶體配置次數，提升整體執行效率。

#### 避免淺層複製與 Double Free

由於多項式內部包含大量動態配置的節點，若直接採用編譯器預設之複製行為，將造成多個物件共用相同串列結構，進而衍生記憶體管理問題。

為確保每個多項式物件皆擁有獨立的資料空間，本系統實作：

- 複製建構子（Copy Constructor）
- 賦值運算子（Assignment Operator）
- 解構子（Destructor）

完整遵循 Rule of Three。

在複製建構與賦值過程中，皆重新建立新的節點鏈結並複製內容，而非直接複製指標位址；同時於賦值前檢查：

```cpp
this != &a
```

避免自我賦值問題。透過深層複製（Deep Copy）機制，可有效防止淺層複製（Shallow Copy）所造成的 Double Free、Dangling Pointer 與記憶體洩漏等錯誤。

### 3. 開發過程中遭遇之問題與解決方案

在系統設計與測試階段，主要遭遇並克服了以下四項技術挑戰：

<br>

**環狀串列終止條件與無窮迴圈問題**：

- *問題1*：不同於一般單向鏈結串列以 `nullptr` 作為結束標記，環狀鏈結串列的尾端節點會重新指向首節點。若仍以：

```cpp
while (curr != nullptr)
```

作為走訪條件，將無法正確停止並造成無窮迴圈。此外，空串列與非空串列的判斷邏輯也較容易出錯。

> *解法*：建立帶首節點（Header Node）的環狀結構，初始化時設定：

```cpp
header->link = header;
header->data.exp = -1;
```

並將首節點作為統一的終止判斷依據。透過定義：

```cpp
Begin() = header->link
End()   = header
```

使空串列時立即滿足 `Begin() == End()`，所有走訪與多項式運算皆能以一致方式安全終止，大幅簡化邊界條件處理。

<br>

**亂序輸入、同類項合併與零項刪除機制**：

- *問題2*：使用者可能未遵循降冪格式輸入，也可能重複輸入相同次方的項目。此外，當同類項合併後係數相消為 0 時，亦必須將該節點從多項式中移除。

> *解法*：於 `NewTerm()` 中使用 `prev` 與 `curr` 雙指標搜尋適當插入位置，以維持串列始終保持降冪排列。若發現相同指數存在，則直接進行係數累加；當合併後係數變為 0 時，立即調整鏈結關係將該節點移除，並將節點歸還至 Available-Space List（`av`）回收池，確保內部結構始終只保留有效的非零項。

<br>

**多項式減法之負號處理問題**：

- *問題3*：在實作多項式減法（`operator-`）時，若第二個多項式存在某些第一個多項式不存在的次方項，容易因邏輯疏忽而直接加入結果，使運算結果產生符號錯誤。

> *解法*：於雙迭代器同步走訪過程中，當偵測到：

```cpp
aIt->exp < bIt->exp
```

時，表示目前次方僅存在於第二個多項式。此時將其係數取負值後再加入結果：

```cpp
-bIt->coef
```

確保所有缺失項皆能正確反映減法運算之數學意義。

<br>

**非負整數指數限制與負指數輸入防呆**：

- *問題4*：依據多項式定義，指數必須為非負整數（e ≥ 0）。此外，本系統將：

```cpp
header->data.exp = -1
```

作為環狀串列的哨兵值，若允許使用者輸入負數指數，將可能與內部判斷機制產生衝突。

> *解法*：於輸入運算子 `operator>>` 與 `NewTerm()` 前端加入合法性檢查，一旦發現：

```cpp
exp < 0
```

即立即顯示錯誤訊息並略過該項資料。此機制不僅符合多項式數學定義，也能有效保護 Header Node 哨兵機制的正確性與系統穩定性。
### 4. 系統實作優缺點分析

**優點**：

- 插入與刪除效率佳：採用環狀鏈結串列作為底層結構，新增項目或刪除係數為 0 的節點時僅需修改相鄰節點鏈結關係，不需像陣列版本進行大量元素搬移。

- 動態擴充彈性高：節點按照需求逐一配置，無須預先規劃容量，也不需執行整體擴容與資料複製，適合項數變動頻繁的多項式運算。

- Available-Space List 提升資源利用率：透過靜態回收池（`av`）重複利用已釋放節點，可有效降低頻繁呼叫 `new` 與 `delete` 所產生的系統配置成本，特別適用於乘法運算產生大量中間結果的情境。

- Header Node 簡化邊界條件：將首節點指數設定為 `-1` 作為哨兵（Sentinel），使加減法運算與串列走訪不需額外處理 `nullptr`，有效降低程式複雜度與錯誤發生機率。

- 泛型模板設計具備良好擴充性：透過 `template <class T>` 建立與型別無關的資料結構，除了本題使用的整數係數外，亦可輕易擴充至浮點數或其他數值型別。

- Iterator 封裝提升程式可維護性：利用 `ChainIterator` 封裝節點走訪行為，使高層演算法不需直接操作裸指標（Raw Pointer），提升程式可讀性與維護性。

---

**缺點與限制**：

- 缺乏記憶體連續性：鏈結串列節點分散於堆積區（Heap）各處，無法像陣列擁有良好的快取區域性（Cache Locality），大量走訪時快取命中率較低。

- 不支援隨機存取：若欲存取特定位置節點，必須由串列起點逐步走訪，無法像陣列透過索引直接存取資料。

- 額外指標空間開銷：每個節點除儲存資料外，還需額外維護一個鏈結指標，使整體記憶體消耗高於純資料陣列。

- 尾端插入成本偏高：目前 `Chain` 僅維護 `header` 指標，每次執行 `InsertBack()` 時皆需由首節點尋訪至尾端，因此單次插入成本為 $O(k)$。

- 乘法複雜度仍偏高：乘法運算採逐項相乘並持續累加之方式實作，當多項式規模增大時，中間結果快速膨脹，容易形成整體效能瓶頸。

---

**未來可改善方向**：

- 增設尾指標（Tail Pointer）：
  - 於 `Chain` 類別中額外維護：

```cpp
ChainNode<T>* last;
```

  使 `InsertBack()` 能直接於尾端插入節點，將時間複雜度由 $O(k)$ 降至 $O(1)$，並可進一步改善加減法與複製建構子的整體效率。

- 優化乘法演算法：
  - 目前乘法採逐輪建立暫存多項式並透過加法累加結果，可考慮改為先蒐集所有乘積項後統一排序與合併，降低重複走訪成本。

- 導入 Move Semantics：
  - 額外實作 Move Constructor 與 Move Assignment Operator，遵循 Rule of Five 設計，可避免大型多項式於物件回傳時產生不必要的深層複製開銷。

- 使用 STL 容器重構：
  - 若未來不受作業限制，可嘗試以 `std::list` 或其他標準容器重新實作，進一步提升程式可維護性與程式碼簡潔度。
## 結論

### 1. 系統設計與健壯性成就

- 成功利用環狀鏈結串列完成多項式 ADT 的實作，依序建立 `ChainNode`、`Chain`、`ChainIterator` 與 `Polynomial` 等類別，讓底層串列管理與多項式運算可以分開處理，使整體程式架構更加清楚。

- 透過首節點（Header Node）與 `exp = -1` 的設計，讓環狀串列的走訪與多項式加減法更容易判斷結束條件，降低因指標操作錯誤而造成無窮迴圈的風險。

- 在 `NewTerm()` 中整合降冪排序、同類項合併、零項刪除及負指數檢查等功能，能自動處理使用者輸入順序錯誤、重複次方及非法資料等問題，提高程式穩定性。

- 遵循 Rule of Three 完成複製建構子、賦值運算子與解構子，並搭配 Available-Space List（`av`）進行節點回收與重複利用，避免記憶體洩漏與 Double Free 等問題發生。

---

### 2. 理論演算法與功能驗證

- 完成多項式加法（`+`）、減法（`-`）、乘法（`*`）以及代入求值（`Evaluate`）等基本功能，並透過運算子多載讓使用方式更接近一般數學表示法。

- 程式能正確處理亂序輸入、重複次方、自動合併、零項抵銷、負指數輸入以及深層複製等情況，各項測試結果皆符合預期。

- 與作業二使用的動態陣列相比，本次改採環狀鏈結串列後，不再需要進行大量資料搬移，使插入與刪除操作更加方便，也讓自己更深入理解不同資料結構之間的差異。

- 透過實作 Header Node、Iterator 與 Available-Space List 等課堂所學內容，不僅完成作業要求的功能，也對鏈結串列的設計與記憶體管理有更實際的認識。
## 心得討論

### 1. 從連續陣列到環狀鏈結串列的思維轉換

- 透過本次作業，我更能體會不同資料結構之間的優缺點與適用情境。

> 在作業二中，我使用動態陣列儲存多項式資料。雖然陣列在走訪時效率很好，但當需要插入新項目或刪除項目時，往往需要搬移許多資料。這次改用環狀鏈結串列後，新增或刪除節點只需要調整指標連結即可完成，不需要移動其他資料內容。此外，透過 Header Node 的設計，也讓串列走訪與終止條件的判斷更加方便，使我更了解鏈結串列在動態資料管理上的優勢。

<br>

### 2. 泛型模板（Template）與迭代器（Iterator）的學習

- 透過實作 `ChainIterator`，對 C++ 泛型程式設計與資料結構封裝有更深入的認識。

> 過去在撰寫鏈結串列時，大多直接使用指標進行節點走訪，需要不斷操作 `curr = curr->link`。本次自行設計 `ChainIterator` 並重載相關運算子後，可以利用 `++it` 與 `it->coef` 的方式操作資料，程式碼變得更加整齊且容易閱讀。也讓我理解 STL 容器中的 Iterator 是如何幫助開發者簡化資料存取流程。

<br>

### 3. Available-Space List 資源回收池的實作體會

- 實作課本中的 Available-Space List 後，讓我對動態記憶體管理有更實際的理解。

> 在進行多項式乘法時，程式會建立許多暫時性的節點與中間結果。如果每次都重新配置記憶體，將會增加額外負擔。透過 `av` 回收池的設計，可以將已經不再使用的節點保留下來，在下次需要時重新利用，不但能減少配置次數，也讓我更了解記憶體重複利用的概念。

<br>

### 4. 邊界條件與防禦性程式設計的重要性

- 本次作業讓我體會到，許多程式錯誤往往來自邊界條件而不是主要演算法。

> 由於系統將首節點的指數設為 `-1` 作為哨兵值，因此若允許使用者輸入負數指數，可能會影響整體判斷邏輯。因此我在 `operator>>` 與 `NewTerm()` 中加入負指數檢查機制，避免非法資料進入系統。透過這些防呆設計，也讓我更重視輸入驗證與例外情況處理的重要性。

<br>

### 5. 新詞彙的學習

#### `template <class T>`（泛型模板）

> 透過模板機制，可以讓同一份程式碼適用於不同資料型別。例如原本使用 `Polynomial<int>`，未來若需要改成浮點數係數，只需改成 `Polynomial<float>` 即可，不需要重新撰寫整個類別。

#### `ChainIterator`（迭代器）

> Iterator 提供一種統一的資料走訪方式，能夠將複雜的指標操作封裝起來，使使用者可以透過較簡潔的語法存取資料。

#### `Available-Space List`（可用空間串列）

> Available-Space List 是一種節點回收與重複利用的機制。透過維護一條回收串列，可以避免頻繁配置與釋放記憶體，提高資源使用效率。
