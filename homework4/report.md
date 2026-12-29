# 41443105
## 四資工二甲 鄭品均
## Homework 4 作業 稀疏矩陣
## 解題說明
- 多首節點環狀串列（`H`、`H0`～`Hp-1`）
 ![多首節點環狀串列](4_26.jpg)
- `av` 空間回收池（Available-Space List）

### 需求
依照課本多首節點環狀串列表示法，以 C++ 實作稀疏矩陣（Sparse Matrix）類別與以下 9 項必做功能：
- **(a)** `istream& operator>>(istream& is, Matrix& m)`：讀入矩陣維度與非零三元組 `(row, col, value)`，建立內部多首節點環狀串列。
- **(b)** `ostream& operator<<(ostream& os, const Matrix& m)`：按列、同列內按行順序輸出矩陣的非零項（純空格分隔，無逗號與括號）。
- **(c)** `Matrix(const Matrix& a)`：複製建構子（Deep Copy），配置獨立節點複製矩陣 `a`。
- **(d)** `const Matrix& operator=(const Matrix& a)`：賦值運算子，先回收自身舊節點至 `av`，再深層複製矩陣 `a`。
- **(e)** `~Matrix()`：解構子，將矩陣所有節點歸還至 Available-Space List（`av` 回收池）。
- **(f)** `Matrix operator+(const Matrix& b) const`：矩陣加法，回傳 `*this + b`。
- **(g)** `Matrix operator-(const Matrix& b) const`：矩陣減法，回傳 `*this - b`。
- **(h)** `Matrix operator*(const Matrix& b) const`：矩陣乘法，回傳 `*this * b`。
- **(i)** `Matrix Transpose() const`：矩陣轉置，回傳 `*this` 的轉置矩陣。

### 解題策略
1. **多首節點環狀結構**：
   - 使用總首節點 `H`（`head = false`）記錄矩陣列數 `row`、行數 `col` 與非零項數 `value`，其 `right` 指向 `H0`。
   - 建立 $p = \max(\text{row}, \text{col})$ 個列／行首節點 `H0`～`Hp-1`（`head = true`），透過 `next` 欄位串接成一個環狀串列。
   - 每個非零元素同時加入所屬列的 `right` 環狀串列與所屬行的 `down` 環狀串列，使列走訪與行走訪各自獨立。
2. **空間回收池（Available-Space List, `av`）**：
   - 維護靜態指標 `av`，矩陣清空或解構時透過 `right` 欄位將廢棄節點串進去回收池，需要新節點時優先由 `GetNode()` 從 `av` 取用，降低 `new` / `delete` 的系統開銷。
3. **維度與邊界防呆**：
   - 輸入時檢查列、行值是否越界
   - 加減法前驗證維度是否相同
   - 乘法前驗證 `A` 的行數是否等於 `B` 的列數
   - 累加後若係數相消為 `0`，則同步斷開列環(紅色線)與行環(藍綠色線)並將節點還給 `av`。

---
## 程式實作
### IDE: Visual Studio 2019 （`g++` 編譯）


```cpp
#include <iostream>
#include <algorithm>
using namespace std;

struct Triple {
    int row, col, value;
};

class Matrix;

class MatrixNode {
    friend class Matrix;
    friend istream& operator>>(istream&, Matrix&);
    friend ostream& operator<<(ostream&, const Matrix&);
private:
    MatrixNode* down, * right;
    bool head;
    union {
        MatrixNode* next;
        Triple triple;
    };
public:
    MatrixNode(bool b, Triple* t = nullptr) {
        head = b;
        if (b) {
            right = down = this;
            next = this;
        }
        else {
            if (t) triple = *t;
            else triple = { 0, 0, 0 };
            right = down = this;
        }
    }
};

class Matrix {
    friend istream& operator>>(istream&, Matrix&);
    friend ostream& operator<<(ostream&, const Matrix&);
private:
    MatrixNode* headnode;
    static MatrixNode* av;

    static MatrixNode* GetNode(bool b, Triple* t = nullptr) {
        if (av != nullptr) {
            MatrixNode* x = av;
            av = av->right;
            x->head = b;
            if (b) {
                x->right = x->down = x;
                x->next = x;
            }
            else {
                if (t) x->triple = *t;
                else x->triple = { 0, 0, 0 };
                x->right = x->down = x;
            }
            return x;
        }
        return new MatrixNode(b, t);
    }

    static void RetNode(MatrixNode* x) {
        x->right = av;
        av = x;
    }

    void Clear() {
        if (!headnode) return;
        MatrixNode* x = headnode->right;
        headnode->right = av;
        av = headnode;
        while (x != headnode) {
            MatrixNode* y = x->right;
            x->right = av;
            av = y;
            x = x->next;
        }
        headnode = nullptr;
    }

    void InitEmpty(int r, int c) {
        Triple s = { r, c, 0 };
        headnode = GetNode(false, &s);
        int p = max(r, c);
        if (p == 0) {
            headnode->right = headnode;
            return;
        }
        MatrixNode** h = new MatrixNode * [p];
        for (int i = 0; i < p; ++i) h[i] = GetNode(true, nullptr);
        for (int i = 0; i < p - 1; ++i) h[i]->next = h[i + 1];
        h[p - 1]->next = headnode;
        headnode->right = h[0];
        delete[] h;
    }

    void InsertNode(int r, int c, int v) {
        if (v == 0 || !headnode) return;
        MatrixNode* h = headnode->right;
        for (int i = 0; i < r; ++i) h = h->next;

        MatrixNode* rPrev = h;
        MatrixNode* rCurr = h->right;
        while (rCurr != h && rCurr->triple.col < c) {
            rPrev = rCurr;
            rCurr = rCurr->right;
        }

        if (rCurr != h && rCurr->triple.col == c) {
            rCurr->triple.value += v;
            if (rCurr->triple.value == 0) {
                rPrev->right = rCurr->right;
                MatrixNode* hc = headnode->right;
                for (int i = 0; i < c; ++i) hc = hc->next;
                MatrixNode* cPrev = hc;
                while (cPrev->down != rCurr) cPrev = cPrev->down;
                cPrev->down = rCurr->down;
                RetNode(rCurr);
                headnode->triple.value--;
            }
            return;
        }

        MatrixNode* hc = headnode->right;
        for (int i = 0; i < c; ++i) hc = hc->next;
        MatrixNode* cPrev = hc;
        MatrixNode* cCurr = hc->down;
        while (cCurr != hc && cCurr->triple.row < r) {
            cPrev = cCurr;
            cCurr = cCurr->down;
        }

        Triple t = { r, c, v };
        MatrixNode* n = GetNode(false, &t);
        n->right = rCurr;
        rPrev->right = n;
        n->down = cCurr;
        cPrev->down = n;
        headnode->triple.value++;
    }

public:
    Matrix(int r = 0, int c = 0) : headnode(nullptr) {
        InitEmpty(r, c);
    }

    Matrix(const Matrix& a) : headnode(nullptr) {
        if (!a.headnode) {
            InitEmpty(0, 0);
            return;
        }
        InitEmpty(a.headnode->triple.row, a.headnode->triple.col);
        MatrixNode* h = a.headnode->right;
        while (h != a.headnode) {
            for (MatrixNode* p = h->right; p != h; p = p->right) {
                InsertNode(p->triple.row, p->triple.col, p->triple.value);
            }
            h = h->next;
        }
    }

    const Matrix& operator=(const Matrix& a) {
        if (this != &a) {
            Clear();
            if (!a.headnode) {
                InitEmpty(0, 0);
                return *this;
            }
            InitEmpty(a.headnode->triple.row, a.headnode->triple.col);
            MatrixNode* h = a.headnode->right;
            while (h != a.headnode) {
                for (MatrixNode* p = h->right; p != h; p = p->right) {
                    InsertNode(p->triple.row, p->triple.col, p->triple.value);
                }
                h = h->next;
            }
        }
        return *this;
    }

    ~Matrix() {
        Clear();
    }

    Matrix operator+(const Matrix& b) const {
        if (headnode->triple.row != b.headnode->triple.row ||
            headnode->triple.col != b.headnode->triple.col) {
            cout << "[錯誤] 矩陣維度不同，無法相加！" << endl;
            return Matrix(0, 0);
        }
        Matrix res(headnode->triple.row, headnode->triple.col);
        MatrixNode* ha = headnode->right;
        MatrixNode* hb = b.headnode->right;
        for (int i = 0; i < headnode->triple.row; ++i) {
            MatrixNode* pa = ha->right;
            MatrixNode* pb = hb->right;
            while (pa != ha && pb != hb) {
                if (pa->triple.col < pb->triple.col) {
                    res.InsertNode(pa->triple.row, pa->triple.col, pa->triple.value);
                    pa = pa->right;
                }
                else if (pa->triple.col > pb->triple.col) {
                    res.InsertNode(pb->triple.row, pb->triple.col, pb->triple.value);
                    pb = pb->right;
                }
                else {
                    res.InsertNode(pa->triple.row, pa->triple.col, pa->triple.value + pb->triple.value);
                    pa = pa->right;
                    pb = pb->right;
                }
            }
            while (pa != ha) {
                res.InsertNode(pa->triple.row, pa->triple.col, pa->triple.value);
                pa = pa->right;
            }
            while (pb != hb) {
                res.InsertNode(pb->triple.row, pb->triple.col, pb->triple.value);
                pb = pb->right;
            }
            ha = ha->next;
            hb = hb->next;
        }
        return res;
    }

    Matrix operator-(const Matrix& b) const {
        if (headnode->triple.row != b.headnode->triple.row ||
            headnode->triple.col != b.headnode->triple.col) {
            cout << "[錯誤] 矩陣維度不同，無法相減！" << endl;
            return Matrix(0, 0);
        }
        Matrix res(headnode->triple.row, headnode->triple.col);
        MatrixNode* ha = headnode->right;
        MatrixNode* hb = b.headnode->right;
        for (int i = 0; i < headnode->triple.row; ++i) {
            MatrixNode* pa = ha->right;
            MatrixNode* pb = hb->right;
            while (pa != ha && pb != hb) {
                if (pa->triple.col < pb->triple.col) {
                    res.InsertNode(pa->triple.row, pa->triple.col, pa->triple.value);
                    pa = pa->right;
                }
                else if (pa->triple.col > pb->triple.col) {
                    res.InsertNode(pb->triple.row, pb->triple.col, -pb->triple.value);
                    pb = pb->right;
                }
                else {
                    res.InsertNode(pa->triple.row, pa->triple.col, pa->triple.value - pb->triple.value);
                    pa = pa->right;
                    pb = pb->right;
                }
            }
            while (pa != ha) {
                res.InsertNode(pa->triple.row, pa->triple.col, pa->triple.value);
                pa = pa->right;
            }
            while (pb != hb) {
                res.InsertNode(pb->triple.row, pb->triple.col, -pb->triple.value);
                pb = pb->right;
            }
            ha = ha->next;
            hb = hb->next;
        }
        return res;
    }

    Matrix operator*(const Matrix& b) const {
        if (headnode->triple.col != b.headnode->triple.row) {
            cout << "[錯誤] 矩陣維度不相容，無法相乘！" << endl;
            return Matrix(0, 0);
        }
        Matrix res(headnode->triple.row, b.headnode->triple.col);
        MatrixNode* ha = headnode->right;
        for (int i = 0; i < headnode->triple.row; ++i) {
            if (ha->right != ha) {
                MatrixNode* hb = b.headnode->right;
                for (int j = 0; j < b.headnode->triple.col; ++j) {
                    MatrixNode* pa = ha->right;
                    MatrixNode* pb = hb->down;
                    int sum = 0;
                    while (pa != ha && pb != hb) {
                        if (pa->triple.col < pb->triple.row) pa = pa->right;
                        else if (pa->triple.col > pb->triple.row) pb = pb->down;
                        else {
                            sum += pa->triple.value * pb->triple.value;
                            pa = pa->right;
                            pb = pb->down;
                        }
                    }
                    if (sum != 0) res.InsertNode(i, j, sum);
                    hb = hb->next;
                }
            }
            ha = ha->next;
        }
        return res;
    }

    Matrix Transpose() const {
        Matrix res(headnode->triple.col, headnode->triple.row);
        MatrixNode* hc = headnode->right;
        for (int i = 0; i < headnode->triple.col; ++i) {
            for (MatrixNode* p = hc->down; p != hc; p = p->down) {
                res.InsertNode(p->triple.col, p->triple.row, p->triple.value);
            }
            hc = hc->next;
        }
        return res;
    }

    void PrintDense() const {
        if (!headnode) {
            cout << "[空矩陣]" << endl;
            return;
        }
        int rows = headnode->triple.row;
        int cols = headnode->triple.col;
        cout << "維度 " << rows << "x" << cols
            << " 非零項數: " << headnode->triple.value << endl;
        if (rows == 0 || cols == 0) {
            cout << "  [空矩陣]" << endl;
            return;
        }
        MatrixNode* h = headnode->right;
        for (int i = 0; i < rows; ++i) {
            MatrixNode* p = h->right;
            for (int j = 0; j < cols; ++j) {
                if (p != h && p->triple.col == j) {
                    cout << p->triple.value << "\t";
                    p = p->right;
                }
                else {
                    cout << 0 << "\t";
                }
            }
            cout << endl;
            h = h->next;
        }
    }
};

MatrixNode* Matrix::av = nullptr;

istream& operator>>(istream& is, Matrix& m) {
    Triple s;
    if (!(is >> s.row >> s.col >> s.value)) return is;
    m.Clear();
    m.InitEmpty(s.row, s.col);
    for (int i = 0; i < s.value; ++i) {
        Triple t;
        is >> t.row >> t.col >> t.value;
        if (t.row < 0 || t.row >= s.row || t.col < 0 || t.col >= s.col) {
            cout << "[輸入錯誤] 索引超出範圍 " << t.row << " " << t.col << "，已略過！" << endl;
            continue;
        }
        m.InsertNode(t.row, t.col, t.value);
    }
    return is;
}

ostream& operator<<(ostream& os, const Matrix& m) {
    if (!m.headnode) {
        os << "維度 0x0 非零項數: 0" << endl;
        os << "  [空矩陣 / 全為 0]" << endl;
        return os;
    }
    os << "維度 " << m.headnode->triple.row << "x" << m.headnode->triple.col
        << " 非零項數: " << m.headnode->triple.value << endl;
    if (m.headnode->triple.value == 0) {
        os << "  [空矩陣 / 全為 0]" << endl;
        return os;
    }
    MatrixNode* h = m.headnode->right;
    while (h != m.headnode) {
        for (MatrixNode* p = h->right; p != h; p = p->right) {
            os << "  " << p->triple.row << " " << p->triple.col << " " << p->triple.value << endl;
        }
        h = h->next;
    }
    return os;
}

int main() {
    Matrix A, B;
    int choice;

    while (true) {
        cout << "\n==========================================" << endl;
        cout << "  稀疏矩陣 (多首節點版) 功能測試選單  " << endl;
        cout << "==========================================" << endl;
        cout << "1. 輸入 / 重新設定 矩陣 A 與 B" << endl;
        cout << "2. 計算矩陣加法 (A + B)" << endl;
        cout << "3. 計算矩陣減法 (A - B)" << endl;
        cout << "4. 計算矩陣乘法 (A * B)" << endl;
        cout << "5. 計算矩陣轉置 (A^T 與 B^T)" << endl;
        cout << "6. 顯示矩陣 A & B" << endl;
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
        case 1:
            cout << "\n請輸入矩陣 A (第一行 rows cols terms，接著每行一組 row col value):" << endl;
            cin >> A;
            cout << "請輸入矩陣 B (第一行 rows cols terms，接著每行一組 row col value):" << endl;
            cin >> B;
            cout << ">> 設定完成！" << endl;
            break;
        case 2:
            cout << "\n[加法結果] A + B:\n" << (A + B);
            break;
        case 3:
            cout << "\n[減法結果] A - B:\n" << (A - B);
            break;
        case 4:
            cout << "\n[乘法結果] A * B:\n" << (A * B);
            break;
        case 5:
            cout << "\n[轉置結果] A^T:\n" << A.Transpose();
            cout << "\n[轉置結果] B^T:\n" << B.Transpose();
            break;
        case 6:
            cout << "\n[矩陣 A]\n";
            A.PrintDense();
            cout << "\n[矩陣 B]\n";
            B.PrintDense();
            break;
        default:
            cout << "\n[錯誤] 無效的選項，請重新輸入 0-6！" << endl;
            break;
        }
    }

    return 0;
}
```
---
## 測試與驗證
### 終端機執行結果

#### 測試組一：矩陣 A 與同維度矩陣 B（驗證顯示、加減抵銷、乘法防呆、轉置）
```shell
==========================================
  稀疏矩陣 功能測試選單  
==========================================
1. 輸入 / 重新設定 矩陣 A 與 B
2. 計算矩陣加法 (A + B)
3. 計算矩陣減法 (A - B)
4. 計算矩陣乘法 (A * B)
5. 計算矩陣轉置 (A^T 與 B^T)
6. 顯示矩陣 A & B
0. 離開程式
------------------------------------------
請輸入功能編號 (0-6): 1

請輸入矩陣 A (第一行 rows cols terms，接著每行一組 row col value)::
5 4 5 
0 0 2
1 0 4
1 3 3
3 0 8
4 2 6
請輸入矩陣 B (第一行 rows cols terms，接著每行一組 row col value)::
5 4 3 
0 0 -2
1 3 5
2 1 7
>> 設定完成！

請輸入功能編號 (0-6): 6

[矩陣 A]
維度 5x4 非零項數: 5
2       0       0       0
4       0       0       3
0       0       0       0
8       0       0       0
0       0       6       0

[矩陣 B]
維度 5x4 非零項數: 3
-2      0       0       0
0       0       0       5
0       7       0       0
0       0       0       0
0       0       0       0

請輸入功能編號 (0-6): 2
[加法結果] A + B:
維度 5x4 非零項數: 5
  1 0 4
  1 3 8
  2 1 7
  3 0 8
  4 2 6

請輸入功能編號 (0-6): 3
[減法結果] A - B:
維度 5x4 非零項數: 6
  0 0 4
  1 0 4
  1 3 -2
  2 1 -7
  3 0 8
  4 2 6

請輸入功能編號 (0-6): 4
[乘法結果] A * B:
[錯誤] 矩陣維度不相容，無法相乘！
維度 0x0 非零項數: 0
  [空矩陣 / 全為 0]

請輸入功能編號 (0-6): 5
[轉置結果] A^T:
維度 4x5 非零項數: 5
  0 0 2
  0 1 4
  0 3 8
  2 4 6
  3 1 3

[轉置結果] B^T:
維度 4x5 非零項數: 3
  0 0 -2
  1 2 7
  3 1 5

請輸入功能編號 (0-6): 0
程式結束，感謝使用！

```
#### 測試組二：維度相容矩陣（驗證乘法 A × B）
```shell
請輸入功能編號 (0-6): 1
請輸入矩陣 A (第一行 rows cols terms，接著每行一組 row col value):
2 3 2
0 0 2
1 2 3
請輸入矩陣 B (第一行 rows cols terms，接著每行一組 row col value):
3 2 3
0 1 4
1 0 5
2 1 6
>> 設定完成！

請輸入功能編號 (0-6): 4
[乘法結果] A * B:
維度 2x2 非零項數: 2
  0 1 8
  1 1 18

請輸入功能編號 (0-6): 0
程式結束，感謝使用！
```
---
## 效能分析

### 符號定義
- $r$：矩陣列數（rows）
- $c$：矩陣行數（cols）
- $p = \max(r, c)$：列／行首節點總數（`H0`～`Hp-1`）
- $t$：單一矩陣之非零元素個數（雙矩陣運算時分別以 $t_a, t_b$ 表示；結果矩陣非零項數為 $t_{res}$）

### 各成員函式與運算子複雜度彙整表
| 函式 / 運算子 | 時間複雜度 | 空間複雜度 | 理解說明 |
| :--- | :--- | :--- | :--- |
| **`Matrix(r, c)`**<br>(建構子) | $O(p)$ | $O(p)$ | 建立總首節點 `H` 與 $p$ 個列／行首節點 `H0`～`Hp-1` 並串成環。 |
| **`~Matrix()`**<br>(解構子) | $O(p + t)$ | $O(1)$ | 每一列把整條非零節點與首節點掛回 `av` 回收池，只用暫存指標。 |
| **`Matrix(const &)`**<br>(複製建構子) | $O(p + t \cdot (p + t))$ | $O(p + t)$ | 先建好首節點，再一一走訪來源的 $t$ 個節點並呼叫 `InsertNode` 插入。 |
| **`operator=`**<br>(賦值運算子) | $O(p + t \cdot (p + t))$ | $O(p + t)$ | 先把舊節點全丟回 `av` 回收池，再做深層複製。 |
| **`operator>>`**<br>(串流輸入) | $O(p + t \cdot (p + t))$ | $O(p + t)$ | 讀入維度建首節點，再讀 $t$ 筆三元組逐一呼叫 `InsertNode` 同時接上列環與行環。 |
| **`operator<<`**<br>(串流輸出) | $O(p + t)$ | $O(1)$ | 依序走過每個列首節點 `H0`～`Hp-1` 並印出該列非零項，不額外占空間。 |
| **`operator+`**<br>(矩陣加法) | $O(r + (t_a + t_b) \cdot p)$ | $O(p + t_a + t_b)$ | 逐列雙指標比對欄位大小，相加為 `0` 自動略過，結果最多 $t_a + t_b$ 項。 |
| **`operator-`**<br>(矩陣減法) | $O(r + (t_a + t_b) \cdot p)$ | $O(p + t_a + t_b)$ | 邏輯同加法，遇到 `A` 沒有的項目會明確加上負號 `-pb->value`。 |
| **`operator*`**<br>(矩陣乘法) | $O(r_a \cdot c_b \cdot (t_a + t_b))$ | $O(p + t_{res})$ | 外層取 `A` 的每一列、內層取 `B` 的每一行，沿 `right` 與 `down` 同步比對相乘累加。 |
| **`Transpose()`**<br>(矩陣轉置) | $O(p + t \cdot (p + t))$ | $O(p + t)$ | 沿著原本的行（`down`）走訪，將 `(row, col)` 對調後插入新矩陣。 |
| **`PrintDense()`**<br>(二維陣列顯示) | $O(r \times c)$ | $O(1)$ | 逐列走訪並依欄位補 `0` 輸出完整二維矩陣，邊走邊印不額外開陣列。 |

---
### 例外與邊界測試結果彙整表

| 測試項目 | 輸入操作 / 資料 | 實際輸出結果 | 驗證狀態 |
| :--- | :--- | :--- | :--- |
| **加法維度不合** | 選單 `1` 輸入 A(`2 3 1 / 0 0 5`)、B(`3 2 1 / 0 0 2`)，選單 `2` (`A + B`) | `[錯誤] 矩陣維度不同，無法相加！`<br>`維度 0x0 非零項數: 0`<br>`  [空矩陣 / 全為 0]` | 通過 |
| **減法維度不合** | 同上資料，選單 `3` (`A - B`) | `[錯誤] 矩陣維度不同，無法相減！`<br>`維度 0x0 非零項數: 0`<br>`  [空矩陣 / 全為 0]` | 通過 |
| **輸入索引越界** | 選單 `1` 輸入 A(`3 3 3 / 0 0 4 / 5 1 9 / 1 2 7`) | `[輸入錯誤] 索引超出範圍 5 1，已略過！`<br>顯示 A 時僅保留 `0 0 4` 與 `1 2 7`（非零項數: 2） | 通過 |
| **全部抵銷歸零** | 選單 `1` 輸入 A(`3 3 2 / 0 0 5 / 2 2 -3`)、B(`3 3 2 / 0 0 -5 / 2 2 3`)，選單 `2` (`A + B`) | `維度 3x3 非零項數: 0`<br>`  [空矩陣 / 全為 0]` | 通過 |
| **零矩陣轉置** | 選單 `1` 輸入 A(`3 3 0`)，選單 `5` (`A^T`) | `維度 3x3 非零項數: 0`<br>`  [空矩陣 / 全為 0]` | 通過 |
| **選單超出範圍** | 選單輸入 `9` | `[錯誤] 無效的選項，請重新輸入 0-6！` | 通過 |
| **選單輸入非數字** | 選單輸入 `abc` | `[輸入錯誤] 請輸入 0 到 6 之間的數字！` | 通過 |

---
### 結論

1. 雙環狀指標與空間回收池（`av`）的效率：

- 多首節點環狀串列的核心在於每個非零節點同時掛在「列環（`right`）」與「行環（`down`）」上，並且搭配靜態的可用空間串列 `av`。此舉讓程式在清空或刪除矩陣時，不需要逐一呼叫 `delete`，只要把整條節點透過 `right` 指標直接掛進 `av` 回收池，下次 `GetNode` 需要節點時就能優先拿出來重用。
- 相消為 0 的節點也不會卡在矩陣裡佔空間，而是同步斷開列環與行環後立刻歸還給 `av`，大幅壓低頻繁配置與釋放記憶體的開銷。

  > 因為有這套「`av` 回收池 + 斷環重用」機制，我的程式不用一直反覆向系統要新記憶體，管理起來既乾淨又省資源。

2. 稀疏程度與真正的效能瓶頸：

- 相比傳統二維陣列，多首節點表示法省下大量存 `0` 的空間，在計算矩陣乘法 `A * B` 時，還能直接沿著 `A` 的列指標 `right` 與 `B` 的行指標 `down` 同步跳躍比對，跳過所有為 0 的元素。但一旦資料本身不是「稀疏」而是「稠密」（幾乎每一格都有數字），額外的指標欄位（`down`、`right`、`head`、`next`）與走訪時間就會變成負擔。

- 當 $5 \times 4 = 20$ 格只有 $5$ 個非零項時，只存 5 顆元素節點很省空間。
- 當 $100 \times 100 = 10,000$ 格只有 $20$ 個非零項時，優勢非常明顯，運算幾乎都不用碰到 0。
- 但如果 $100 \times 100$ 格裡有 $9,000$ 個非零項，多存的指標與逐顆找位置的步驟，反而會比直接用二維陣列更佔空間也更慢。

  > 稀疏矩陣不是萬能，它的強項在於「0 很多的時候」，如果數字幾乎塞滿整張表，乖乖用二維陣列反而更划算。

3. 插入效率與防呆機制的擴充思考：

- 本題實作在 `InsertNode()` 插入新節點時，為了維持列環與行環的順序，每次都要從首節點往後找位置，且在寫入時假設維度合理。實務上若要處理超大型矩陣或大量重複插入，可以額外維護各列／各行的尾指標（`last`），讓依序輸入時能在 $O(1)$ 時間直接接在最後面，並搭配更嚴格的例外處理（如重複座標覆蓋或相加提示、輸入非數字時的緩衝區清理），才能讓整個系統更穩定。

  > 把 `last` 尾指標和輸入防呆補齊，就能把原本需要「從頭找到尾」的步驟大幅加快，也不怕使用者不小心打錯字把程式弄當機。

---
## 申論及開發報告

### 選擇多首節點環狀串列與 `av` 回收池的原因

1. 列／行獨立結構與矩陣運算精確對應：

- 每個非零元素同時串在「列環（`right`）」與「行環（`down`）」上，並由總首節點 `H` 與列／行首節點 `H0`～`Hp-1` 統一管理。做加減法時只要沿著列環同步比對欄位，做乘法與轉置時又能直接沿著 `right` 與 `down` 跳躍走訪，完全不用處理矩陣裡佔多數的 `0`，邏輯直覺且好對應數學定義。

2. 空間回收池（`av`）與記憶體重用：

- 透過靜態指標 `av` 作為可用空間串列，在矩陣清空（`Clear`）、解構（`~Matrix`）或元素相加相消為 `0` 時，不逐一呼叫 `delete`，而是直接把廢棄節點透過 `right` 指標掛進 `av` 回收池。下次 `GetNode` 需要節點時就能優先拿出來重用，有效降低頻繁動態配置與釋放記憶體的系統負擔。

3. 只存非零元素，突破二維陣列的空間門檻：

- 傳統二維陣列不管裡面是不是 `0`，都要把整張 $r \times c$ 的表格完整開出來；多首節點環狀串列只會替首節點與真正的非零元素配置空間，當矩陣規模很大但非零項很少時，能大幅節省記憶體。

---

### 優缺點評估

- 優點
  - **空間利用率高（針對稀疏矩陣）**：當非零項數 $t$ 遠小於 $r \times c$ 時，所需空間僅為 $O(p + t)$，不用浪費大量記憶體去存沒有意義的 `0`。
  - **底層指標與回收機制透明可控**：透過自定義的 `MatrixNode`、`GetNode`、`RetNode` 與 `Clear` 管理所有節點與 `av` 回收池，相較於直接依賴現成容器，能更清楚掌握環狀串列接線、斷環與深層複製的底層行為。
  - **列行操作彼此獨立**：乘法 `A * B` 能直接沿著 `A` 的 `right` 與 `B` 的 `down` 同步比對，轉置也能直接沿著 `down` 走訪對調，不需要反覆掃描整張矩陣。

- 缺點
  - **節點額外開銷與快取不友善**：每顆節點除了數值與座標外，還需要額外存 `down`、`right`、`head` 與 `union` 欄位，若輸入的是稠密矩陣（幾乎每一格都不是 `0`），總記憶體用量反而會比傳統二維陣列更大，且指標分散在 Heap 中也較沒有連續陣列的存取效率。
  - **插入需從頭搜尋位置**：目前的 `InsertNode()` 為了維持列環與行環的遞增順序，每次插入都要從該列／該行的首節點往後走訪，沒有額外維護尾指標（`last`），在大量資料循序輸入時會增加額外的搜尋時間。
---
## 心得討論

### 開發遇到的問題與解決方式

1. **相消為 `0` 時必須同時斷開「列環」與「行環」**
   - **問題**：在加法或插入累加時，如果 `(row, col)` 的數值剛好抵銷變成 `0`（例如 `2 + (-2) = 0`），一開始容易只想到把節點從列環（`right`）拔掉並丟進 `av` 回收池，卻忘記行環（`down`）還指著這顆節點，導致後續做轉置或顯示時發生指標錯誤或讀到已回收的資料。
   - **解決方式**：在 `InsertNode()` 中加入明確的判斷，一旦累加後 `value == 0`，就依序完成三步：先用 `rPrev->right = rCurr->right` 斷開列環、再從第 `c` 行首節點往下找前驅 `cPrev->down = rCurr->down` 斷開行環，最後才呼叫 `RetNode(rCurr)` 歸還給 `av` 並將 `headnode->triple.value--`。

2. **減法運算時「A 沒有、但 B 有」的項目漏掉負號**
   - **問題**：撰寫 `operator-` 時直接沿用 `operator+` 的雙指標合併邏輯，結果在遇到 `pa->col > pb->col`（或是 `A` 走完了但 `B` 還有剩餘項目）時忘記反轉正負號，導致算出來的減法結果錯誤。
   - **解決方式**：把 `operator-` 裡面所有來自矩陣 `B` 獨立項的插入值都改成 `-pb->triple.value`，確保 `0 - b = -b` 的數學意義正確。

3. **矩陣維度不相容與輸入異常的防呆處理**
   - **問題**：測試時如果輸入兩組維度不同的矩陣去做加法／減法，或輸入像 `5x4` 乘 `5x4` 這種不符合線性代數規則的乘法，原本沒有檢查會直接跑出錯誤結果甚至當機；另外在選單誤打英文字母也會造成 `cin` 卡進無限迴圈。
   - **解決方式**：在 `operator+` / `operator-` 前檢查 `row`、`col` 是否完全相等，在 `operator*` 前檢查 `A.col == B.row`，在 `operator>>` 檢查索引是否越界，並在 `main()` 選單加上 `!(cin >> choice)` 的 `cin.clear()` 與 `cin.ignore()` 緩衝區清理機制。

4. **輸出格式與選單操作體驗調整**
   - **問題**：一開始 `operator<<` 印出 `(0, 0, 2)` 帶有括號與逗號，在貼進報告或比對數值時視覺上偏雜亂；且原本每次選單迴圈都自動印出整份矩陣 A 與 B，畫面洗得很快。
   - **解決方式**：將輸出改為純空格分隔（`0 0 2`），並把選單 `6` 調整為獨立的「顯示矩陣 A & B」，只在需要確認時呼叫，讓終端機測試畫面更乾淨好讀。
   > 此外新增 `PrintDense()` 供選單 `6` 顯示完整二維矩陣，讓使用者能用 `方陣` 與 `三元組` 兩種方式核對資料。

---
