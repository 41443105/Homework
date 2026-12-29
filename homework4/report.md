# 41443105
## 四資工二甲 鄭品均
## Homework 4 作業 稀疏矩陣
---
## 解題說明
- 多首節點環狀串列（`H`、`H0`～`Hp-1`）
 ![多首節點環狀串列](4_26.jpg)
- `av` 空間回收池（Available-Space List）

### 需求
依據課本《Fundamentals of Data Structures in C++》Chapter 4 的 **Exercise 8（Figure 4.24～4.26）** 多首節點環狀串列表示法，以 C++ 實作稀疏矩陣（Sparse Matrix）類別與以下 9 項必做功能：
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
   - 維護靜態指標 `av`，矩陣清空或解構時透過 `right` 欄位將廢棄節點串入回收池，需要新節點時優先由 `GetNode()` 從 `av` 取用，降低頻繁 `new` / `delete` 的系統開銷。
3. **維度與邊界防呆**：
   - 輸入時檢查列、行索引是否越界；加減法前驗證維度是否相同；乘法前驗證 `A` 的行數是否等於 `B` 的列數；累加後若係數相消為 `0`，則同步斷開列環與行環並將節點歸還給 `av`。

---
## 程式實作
### IDE: VS Code（`g++` 編譯）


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
    MatrixNode *down, *right;
    bool head;
    union {
        MatrixNode *next;
        Triple triple;
    };
public:
    MatrixNode(bool b, Triple* t = nullptr) {
        head = b;
        if (b) {
            right = down = this;
            next = this;
        } else {
            if (t) triple = *t;
            else triple = {0, 0, 0};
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
            } else {
                if (t) x->triple = *t;
                else x->triple = {0, 0, 0};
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
        Triple s = {r, c, 0};
        headnode = GetNode(false, &s);
        int p = max(r, c);
        if (p == 0) {
            headnode->right = headnode;
            return;
        }
        MatrixNode** h = new MatrixNode*[p];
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

        Triple t = {r, c, v};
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
                } else if (pa->triple.col > pb->triple.col) {
                    res.InsertNode(pb->triple.row, pb->triple.col, pb->triple.value);
                    pb = pb->right;
                } else {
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
                } else if (pa->triple.col > pb->triple.col) {
                    res.InsertNode(pb->triple.row, pb->triple.col, -pb->triple.value);
                    pb = pb->right;
                } else {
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
        cout << "  稀疏矩陣 (多首節點版 Ex8) 功能測試選單  " << endl;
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
            cout << "\n[矩陣 A]\n" << A;
            cout << "\n[矩陣 B]\n" << B;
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
| **`~Matrix()`**<br>(解構子) | $O(p + t)$ | $O(1)$ | 逐列把整條非零節點與首節點掛回 `av` 回收池，只用暫存指標。 |
| **`Matrix(const &)`**<br>(複製建構子) | $O(p + t \cdot (p + t))$ | $O(p + t)$ | 先建好首節點，再逐一走訪來源的 $t$ 個節點並呼叫 `InsertNode` 插入。 |
| **`operator=`**<br>(賦值運算子) | $O(p + t \cdot (p + t))$ | $O(p + t)$ | 先把舊節點全丟回 `av` 回收池，再做深層複製。 |
| **`operator>>`**<br>(串流輸入) | $O(p + t \cdot (p + t))$ | $O(p + t)$ | 讀入維度建首節點，再讀 $t$ 筆三元組逐一呼叫 `InsertNode` 同時接上列環與行環。 |
| **`operator<<`**<br>(串流輸出) | $O(p + t)$ | $O(1)$ | 依序走過每個列首節點 `H0`～`Hp-1` 並印出該列非零項，不額外占空間。 |
| **`operator+`**<br>(矩陣加法) | $O(r + (t_a + t_b) \cdot p)$ | $O(p + t_a + t_b)$ | 逐列雙指標比對欄位大小，相加為 `0` 自動略過；結果最多 $t_a + t_b$ 項。 |
| **`operator-`**<br>(矩陣減法) | $O(r + (t_a + t_b) \cdot p)$ | $O(p + t_a + t_b)$ | 邏輯同加法，遇到 `A` 沒有的項目會明確加上負號 `-pb->value`。 |
| **`operator*`**<br>(矩陣乘法) | $O(r_a \cdot c_b \cdot (t_a + t_b))$ | $O(p + t_{res})$ | 外層取 `A` 的每一列、內層取 `B` 的每一行，沿 `right` 與 `down` 同步比對相乘累加。 |
| **`Transpose()`**<br>(矩陣轉置) | $O(p + t \cdot (p + t))$ | $O(p + t)$ | 沿著原本的行（`down`）走訪，將 `(row, col)` 對調後插入新矩陣。 |

---
## 測試與驗證
### 終端機執行結果

#### 測試組一：Figure 4.25 矩陣 A 與同維度矩陣 B（驗證顯示、加減抵銷、乘法防呆、轉置）
```shell
$ g++ SparseMatrix_Ex8.cpp -o SparseMatrix_Ex8.exe
$ .\SparseMatrix_Ex8.exe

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

請輸入矩陣 A (rows cols terms 接著各組 row col value):
5 4 5 
0 0 2
1 0 4
1 3 3
3 0 8
4 2 6
請輸入矩陣 B (rows cols terms 接著各組 row col value):
5 4 3 
0 0 -2
1 3 5
2 1 7
>> 設定完成！

請輸入功能編號 (0-6): 6
[矩陣 A]
維度 5x4 非零項數: 5
  0 0 2
  1 0 4
  1 3 3
  3 0 8
  4 2 6

[矩陣 B]
維度 5x4 非零項數: 3
  0 0 -2
  1 3 5
  2 1 7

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
請輸入功能編號 (0-6): 0
程式結束，感謝使用！

```
---
## 結論
本次作業成功以 C++ 實作基於 **多首節點環狀串列（Figure 4.26 / Exercise 8）** 的稀疏矩陣類別，完整支援輸入輸出、深層複製、賦值、解構回收池（`av`），以及矩陣加減乘與轉置等 9 項操作。透過互動式選單（0–6）與兩組測試資料驗證，程式能正確處理零項抵銷斷環回收、減法負號反轉、維度不相容防呆，並以純空格格式清晰輸出非零元素。

---
## 心得討論
- 開發遇到的問題與解決方式
- 優缺點分析與總結
---
