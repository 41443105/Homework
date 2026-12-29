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
