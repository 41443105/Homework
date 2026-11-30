- 41443105
    - 四資工二甲 鄭品均
    - Homework 3 作業 Polynomial (Circular Linked Lists)
    - 解題說明
        - 本題要實作以**帶首節點的環狀鏈結串列（Circular Linked Lists with Header Nodes）**為底層結構的多項式抽象資料型態（Polynomial ADT）。相較於作業二的連續動態陣列，本次改以節點串接與 `template <class T>` 泛型模板實作，支援整數係數多項式的加法（`+`）、減法（`-`）、乘法（`*`）、代入求值（`Evaluate`），以及標準輸入輸出串流運算子多載（`>>` 與 `<<`）。多項式以降冪形式表示為各非零項之集合：$$p(x) = a_0 x^{e_0} + a_1 x^{e_1} + \dots + a_n x^{e_n}$$ 其中 $a_i$ 為非零係數（本題預設 `int`），$e_i$ 為非負整數指數（`int`，且 $e_0 > e_1 > \dots > e_n \ge 0$）。輸入格式為 `n, c1, e1, c2, e2, ...`，程式需能正確處理亂序輸入、同類項合併、負指數防呆與記憶體回收。
        - 需求
            - 依序實作 `ChainNode`、`Chain`、`ChainIterator` 與 `Polynomial` 四大泛型類別，並實作 **Available-Space List（加分項）** 提升動態節點配置效率。
            - 支援多項式輸入輸出多載（`>>` 與 `<<`），並格式化輸出正負號、一次項、常數項與純零多項式。
            - 實作複製建構子、賦值運算子（`=`）與解構子（將整條串列歸還至 `av` 回收池）。
            - 支援多項式加法（`+`）、減法（`-`）、乘法（`*`）與代入求值（`Evaluate(float x)`）。
        - 解題策略
            - 五階段分層模板設計
                - `ChainNode<T>`：封裝節點資料 `data` 與後繼指標 `link`。
                - `Chain<T>`：管理帶首節點（`header`）的單向環狀串列與靜態可用空間串列（`av`）。
                - `ChainIterator<T>`：封裝指標走訪操作（`*`、`->`、`++`、`==`、`!=`），使高層運算無需直接操作裸指標。
                - `Polynomial<T>`：內部維護 `Chain<Term<T>>`，專注於多項式代數邏輯。
            - Header Node 哨兵機制（`exp = -1`）
                - 初始化時建立首節點並將其指數設為 `-1`（`header->data.exp = -1`），尾端節點指回 `header`。
                - 執行加法或減法雙迭代器比對時，任一方繞回 `header` 即遇到 `-1`（必小於任何非負指數），迴圈無需額外判斷 `nullptr` 或撰寫收尾迴圈即可自然終止。
            - Available-Space List 回收機制（加分項）
                - 透過靜態指標 `av` 維護閒置節點串列。配置節點（`GetNode`）時優先從 `av` 取出舊節點；解構或清空多項式（`ReturnCircularList`）時，僅需將串列尾端接上原 `av` 並更新 `av = header`，即可完成整條串列的資源回收。
            - 插入防呆機制（NewTerm）
                - 攔截負數指數（`exp < 0`）並顯示錯誤提示；自動維持嚴格降冪排序、合併重複指數項，若係數相消為 `0` 則即時移除節點並推入 `av` 回收池。
    - 程式實作
        - IDE: Microsoft Visual Studio Code C/C++
        - 檔案名稱: Polynomial_CircularList.cpp
            - ```cpp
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
                  friend class Polynomial<T>;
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
                  friend class Polynomial<T>;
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
                  friend class Polynomial<T>;
              public:
                  typedef ChainIterator<T> iterator;

              private:
                  ChainNode<T>* header;    // 首節點 (Header Node)
                  static ChainNode<T>* av; // 階段 5 (加分項)：Available-Space List 回收池

              public:
                  // 從 av 回收池取得節點，若無閒置節點才向系統 new
                  static ChainNode<T>* GetNode(const T& element = T(), ChainNode<T>* next = nullptr) {
                      ChainNode<T>* x;
                      if (av != nullptr) {
                          x = av;
                          av = av->link;
                          x->data = element;
                          x->link = next;
                      } else {
                          x = new ChainNode<T>(element, next);
                      }
                      return x;
                  }

                  // 將整條環狀串列（含 header）掛回 av 回收池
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

                  // 預設建構子：建立空的環狀串列
                  Chain() {
                      header = GetNode();
                      header->link = header;
                  }

                  // 解構子：利用 Available List 歸還所有節點
                  ~Chain() {
                      ReturnCircularList();
                  }

                  iterator Begin() const { return iterator(header->link); }
                  iterator End() const { return iterator(header); }

                  // 在串列尾端（header 之前）插入新元素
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
                  // 預設建構子：設定 Header Node 的 exp = -1 作為迴圈終止哨兵
                  Polynomial() {
                      poly.header->data.exp = -1;
                  }

                  // (c) 複製建構子 (Deep Copy)
                  Polynomial(const Polynomial<T>& a) {
                      poly.header->data.exp = -1;
                      for (auto it = a.poly.Begin(); it != a.poly.End(); ++it) {
                          poly.InsertBack(*it);
                      }
                  }

                  // (d) 賦值運算子 (=)
                  const Polynomial<T>& operator=(const Polynomial<T>& a) {
                      if (this != &a) {
                          poly.ReturnCircularList(); // 先將舊串列歸還給 av
                          poly.header = Chain<Term<T>>::GetNode(Term<T>(0, -1));
                          poly.header->link = poly.header;
                          for (auto it = a.poly.Begin(); it != a.poly.End(); ++it) {
                              poly.InsertBack(*it);
                          }
                      }
                      return *this;
                  }

                  // (e) 解構子 (自動呼叫 poly 的 ~Chain() 歸還節點至 av)
                  ~Polynomial() {}

                  // (a) 輸入運算子 >>
                  friend istream& operator>>(istream& is, Polynomial<T>& x) {
                      int n;
                      if (!(is >> n)) return is;

                      x.poly.ReturnCircularList();
                      x.poly.header = Chain<Term<T>>::GetNode(Term<T>(0, -1));
                      x.poly.header->link = x.poly.header;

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

                  // (b) 輸出運算子 <<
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
                          } else {
                              if (c == 1) os << "x^" << e;
                              else os << c << "x^" << e;
                          }
                          first = false;
                      }
                      return os;
                  }

                  // 有序插入並合併同類項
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
                      } else {
                          ChainNode<Term<T>>* newNode = Chain<Term<T>>::GetNode(Term<T>(coef, exp), curr);
                          prev->link = newNode;
                      }
                  }

                  // (f) 多項式加法 operator+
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
                          } else if (aIt->exp < bIt->exp) {
                              c.poly.InsertBack(*bIt);
                              ++bIt;
                          } else {
                              c.poly.InsertBack(*aIt);
                              ++aIt;
                          }
                      }
                      return c;
                  }

                  // (g) 多項式減法 operator-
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
                          } else if (aIt->exp < bIt->exp) {
                              c.poly.InsertBack(Term<T>(-bIt->coef, bIt->exp));
                              ++bIt;
                          } else {
                              c.poly.InsertBack(*aIt);
                              ++aIt;
                          }
                      }
                      return c;
                  }

                  // (h) 多項式乘法 operator*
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

                  // (i) 代入求值 Evaluate
                  float Evaluate(float x) const {
                      float result = 0.0f;
                      for (auto it = poly.Begin(); it != poly.End(); ++it) {
                          result += it->coef * pow(x, it->exp);
                      }
                      return result;
                  }
              };

              int main() {
                  Polynomial<int> p1, p2;

                  cout << "請輸入多項式 1 (項數 係數1 指數1 係數2 指數2...):" << endl;
                  cin >> p1;

                  cout << "請輸入多項式 2 (項數 係數1 指數1 係數2 指數2...):" << endl;
                  cin >> p2;

                  cout << "\nP1(x) = " << p1 << endl;
                  cout << "P2(x) = " << p2 << endl;

                  cout << "P1 + P2 = " << (p1 + p2) << endl;
                  cout << "P1 - P2 = " << (p1 - p2) << endl;
                  cout << "P1 * P2 = " << (p1 * p2) << endl;

                  Polynomial<int> p3(p1);
                  Polynomial<int> p4;
                  p4 = p2;
                  cout << "複製 P3(P1) = " << p3 << endl;
                  cout << "賦值 P4 = P2 = " << p4 << endl;

                  float x;
                  cout << "\n請輸入要帶入的 x 值:" << endl;
                  cin >> x;
                  cout << "P1(" << x << ") = " << p1.Evaluate(x) << endl;
                  cout << "P2(" << x << ") = " << p2.Evaluate(x) << endl;

                  return 0;
              }
              ```
    - 效能分析
        - 符號定義
            - $m$：主動呼叫運算的多項式（`*this`）身上有幾項。
            - $n$：當成參數傳入的多項式（`b`）有幾項，或是鍵盤一次輸入的總項數。
            - $k$：單一多項式在某個當下內部串列已經存了多少項。
        - 各成員函式與運算子複雜度彙整表
            - | 函式 / 運算子 | 時間複雜度 | 空間複雜度 | 演算法行為與空間配置說明 |
            - | :--- | :--- | :--- | :--- |
            - | **`Polynomial()`**<br>(預設建構子) | $O(1)$ | $O(1)$ | 向 `GetNode` 取得單一首節點（`header`），設指數為 `-1` 並指向自己。 |
            - | **`~Polynomial()`**<br>(解構子) | $O(k)$ | $O(1)$ | 呼叫 `ReturnCircularList()` 尋訪至尾端節點，並整條掛回 `av` 回收池。 |
            - | **`Polynomial(const &)`**<br>(複製建構子) | $O(k^2)$ | $O(k)$ | 走訪來源串列 $k$ 項並呼叫 `InsertBack` 逐一複製（若維護 `last` 指標可降至 $O(k)$）。 |
            - | **`operator=`**<br>(賦值運算子) | $O(k^2)$ | $O(k)$ | 先將自身舊節點歸還 `av` 回收池，再深層複製來源串列之 $k$ 個項目。 |
            - | **`NewTerm`**<br>(有序插入新項) | $O(k)$ | $O(1)$ | 走訪尋找降冪插入點與合併同類項需 $O(k)$；配置/釋放節點僅需修改指標 $O(1)$，無陣列搬移開銷。 |
            - | **`operator+`**<br>(多項式加法) | $O((m + n)^2)$ | $O(m + n)$ | 雙迭代器線性比對需 $O(m+n)$，每次透過 `InsertBack` 附加至結果串列（若維護尾指標整體為 $O(m+n)$）。 |
            - | **`operator-`**<br>(多項式減法) | $O((m + n)^2)$ | $O(m + n)$ | 邏輯同加法，遇同次項係數相減為 0 則自動略過；額外空間最多 $m + n$ 項。 |
            - | **`operator*`**<br>(多項式乘法) | $O(m^3 n^2)$ | $O(m \cdot n)$ | 雙重迴圈逐項相乘產生暫存多項式並以 `operator+` 累加；乘積最多包含 $m \times n$ 項。 |
            - | **`Evaluate`**<br>(代入求值) | $O(m)$ | $O(1)$ | 透過 `ChainIterator` 從 `Begin()` 循序走訪至 `End()` 計算冪次累加。 |
            - | **`operator>>`**<br>(串流輸入) | $O(n^2)$ | $O(n)$ | 讀入 $n$ 項並逐項呼叫 `NewTerm` 進行降冪排序與同類項合併。 |
            - | **`operator<<`**<br>(串流輸出) | $O(m)$ | $O(1)$ | 單層迭代器迴圈走訪 $m$ 個非零項進行格式化字串輸出。 |
        - 詳細推導說明
            - 多項式加減法 `operator+` 與 `operator-`
                - 利用 `header->data.exp = -1` 作為哨兵，雙迭代器 `aIt` 與 `bIt` 同步由高次方向低次方比對。每一輪至少有一個迭代器前進，比對次數最多為 $m + n$ 次。
            - 節點動態維護 `NewTerm`
                - 鏈結串列插入與刪除節點時，僅需修改相鄰節點的 `link` 指標（`prev->link = newNode`），不需像作業二陣列那樣把後面所有元素整排向後或向前挪移，消除資料搬移成本。
            - Available-Space List 空間回收效益
                - 乘法運算 `operator*` 在每一輪外層迴圈都會建立與銷毀暫存多項式 `temp`。透過 `GetNode()` 與 `ReturnCircularList()`，銷毀的節點會直接進入 `av` 串列供下一輪重複使用，無需反覆向作業系統申請與釋放記憶體。
    - 測試與驗證
        - 終端機執行結果
            - ```shell
              $ g++ Polynomial_CircularList.cpp -o Polynomial_CircularList.exe
              $ .\Polynomial_CircularList.exe
              請輸入多項式 1 (項數 係數1 指數1 係數2 指數2...):
              3 1 0 3 2 2 1
              請輸入多項式 2 (項數 係數1 指數1 係數2 指數2...):
              4 3 2 9 -2 -4 1 5 0
              [輸入錯誤] 指數不能為負數 (-2)，該項不予加入！

              P1(x) = 3x^2 + 2x + 1
              P2(x) = 3x^2 - 4x + 5
              P1 + P2 = 6x^2 - 2x + 6
              P1 - P2 = 6x - 4
              P1 * P2 = 9x^4 - 6x^3 + 10x^2 + 6x + 5
              複製 P3(P1) = 3x^2 + 2x + 1
              賦值 P4 = P2 = 3x^2 - 4x + 5

              請輸入要帶入的 x 值:
              2
              P1(2) = 17
              P2(2) = 9
              ```
        - 測試案例驗證表
            - | 測試案例 |&nbsp;輸入參數&nbsp;| 預期輸出 | 實際輸出 |
            - |:---|:---|:---|:---|
            - | **【案例一：未按降冪輸入】**<br>多項式 P1(x) | 3 | | |
            - | | 1&emsp;0<br>(常數項先輸) | | |
            - | | 3&emsp;2<br>(二次項) | | |
            - | | 2&emsp;1<br>(一次項) | $3x^2 + 2x + 1$ | $3x^2 + 2x + 1$ |
            - | **【案例二：負數指數防呆】**<br>多項式 P2(x) | 4 | | |
            - | | 3&emsp;2<br>(二次項) | | |
            - | | 9&emsp;-2<br>(負指數項) | 阻擋並印出錯誤提示<br>內部僅保留 $3x^2 - 4x + 5$ | `[輸入錯誤] 指數不能為負數 (-2)，該項不予加入！`<br>$3x^2 - 4x + 5$ |
            - | | -4&emsp;1<br>(一次項) | | |
            - | | 5&emsp;0<br>(常數項) | | |
            - | **【案例三：多項式加法】**<br>$P1(x) + P2(x)$ | （執行 `p1 + p2`） | $6x^2 - 2x + 6$ | $6x^2 - 2x + 6$ |
            - | **【案例四：減法高次抵銷】**<br>$P1(x) - P2(x)$ | （執行 `p1 - p2`）<br>($3x^2$ 相減抵銷為 0) | $6x - 4$ | $6x - 4$ |
            - | **【案例五：多項式乘法】**<br>$P1(x) \times P2(x)$ | （執行 `p1 * p2`） | $9x^4 - 6x^3 + 10x^2 + 6x + 5$ | $9x^4 - 6x^3 + 10x^2 + 6x + 5$ |
            - | **【案例六：代入求值】**<br>$P1(2)$ 與 $P2(2)$ | （代入 $x = 2$ 執行 Evaluate） | $P1(2) = 17$<br>$P2(2) = 9$ | $P1(2) = 17$<br>$P2(2) = 9$ |
            - | **【案例七：深層複製驗證】**<br>`P3(P1)` 與 `P4 = P2` | 呼叫 Copy Constructor 與 `operator=` | $P3 = 3x^2 + 2x + 1$<br>$P4 = 3x^2 - 4x + 5$ | $P3 = 3x^2 + 2x + 1$<br>$P4 = 3x^2 - 4x + 5$ |
    - 申論及開發報告
        - 1. 資料結構選用原因與效益分析
            - 在作業二中使用連續動態陣列（`Term* termArray`），雖然快取命中率高，但每次插入新項或抵銷零項時，都必須將後方元素整排搬移，且空間滿了還要重新配置並拷貝整條陣列。本次改用**帶首節點的環狀鏈結串列**具備以下優勢：
            - 零元素搬移開銷：插入新項或刪除係數為 0 的節點時，只需更改指標指向（`prev->link = newNode`），完全不用搬動其他資料。
            - 無容量上限限制：節點按需動態串接，不需要預估初始 `capacity` 或執行整塊陣列倍增擴容。
            - 環狀哨兵簡化邊界判斷：首節點（Header Node）指回串列開頭且設定 `exp = -1`，讓加減法走訪能像跑操場一樣繞一圈自動結束，大幅減少 `nullptr` 空指標當機風險。
        - 2. C++ 記憶體管理與 Available-Space List
            - 本次記憶體管理結合了 **Rule of Three** 與課本 Section 4.5 的 **Available-Space List（加分項）**：
            - Available-Space List 回收池（`static ChainNode<T>* av`）
                - 傳統鏈結串列在解構時必須一個一個節點呼叫 `delete`，不僅耗時，在多項式乘法產生大量暫存物件時更會頻繁觸發系統記憶體配置。
                - 本實作在類別中維護一條靜態回收串列 `av`，當多項式銷毀時呼叫 `ReturnCircularList()`，直接將整條環狀串列的頭尾接進 `av` 池子裡；下次需要新節點時透過 `GetNode()` 直接從 `av` 領取二手節點重複使用。
            - 避免淺層複製與 Double Free
                - 在複製建構子與賦值運算子 `operator=` 中皆實作深層複製（Deep Copy），賦值前會先檢查 `this != &a` 並將原有串列歸還給 `av`，確保兩個多項式各自擁有獨立的節點鏈，絕不會互相干擾或重複釋放。
        - 3. 開發過程中遭遇之問題與解決方案
            - 環狀串列沒有 `nullptr` 導致無窮迴圈問題
                - 問題1：單向環狀串列頭尾相連，若走訪時寫 `while (curr != nullptr)` 會永遠跳不出迴圈，且空多項式與非空多項式的判斷容易出錯。
                - 解法：建立帶有首節點（Header Node）的環狀結構，初始化時令 `header->link = header` 並設定 `header->data.exp = -1`。定義迭代器 `Begin()` 為 `header->link`、`End()` 為 `header`，當串列為空時 `Begin() == End()` 立即成立，走訪與加減法皆能安全終止。
            - 亂序輸入與同類項自動合併、零項回收
                - 問題2：使用者可能未照降冪輸入或鍵入重複次方，且相消為 `0` 時必須移除節點並回收記憶體。
                - 解法：在 `NewTerm()` 中使用 `prev` 與 `curr` 雙指標尋找降冪插入點。若指數相同則累加係數；當係數歸零時，將 `prev->link` 繞過 `curr` 並直接把 `curr` 推入 `av` 回收池，確保鏈結不斷裂且資源零浪費。
            - 多項式減法（`operator-`）正負號反轉處理
                - 問題3：減法 `P1 - P2` 中，若 `P2` 擁有 `P1` 沒有的次方項，直接照搬會忘記變號。
                - 解法：在雙迭代器比對中，當 `aIt->exp < bIt->exp`（代表 `P2` 次方較大、`P1` 缺該項）時，明確將 `-bIt->coef` 存入結果串列，確保所有剩餘減項皆正確轉為負號。
            - 非負整數指數限制與負次方輸入防呆
                - 問題4：依據數學定義，多項式指數必須為非負整數（e ≥ 0），且本程式將 `header->data.exp = -1` 作為哨兵，若允許輸入 `-1` 會破壞比對機制。
                - 解法：於 `operator>>` 與 `NewTerm()` 前端加入防呆檢查，一旦偵測到 `exp < 0` 即刻印出 `[輸入錯誤] 指數不能為負數` 並略過該項，徹底保護資料結構與數學定義。
        - 4. 系統實作優缺點分析
            - 優點
                - 插入與刪除零搬移：採用鏈結串列結構，插入新項或抵銷零項僅需調整指標指向，不需搬動其他節點。
                - 節點資源高效回收：實作加分項 Available-Space List（`av`），銷毀之串列直接進入回收池重複利用，大幅降低系統配置開銷。
                - 哨兵與迭代器高度抽象化：利用 `exp = -1` 的 Header Node 簡化加減法邊界邏輯，並透過 `ChainIterator` 隔離裸指標操作，程式碼可讀性高。
                - 泛型模板彈性佳：透過 `template <class T>` 設計，除了題目要求的整數係數外，亦能無縫切換為浮點數係數。
            - 缺點與限制
                - 缺乏隨機存取與快取局部性：節點分散配置在記憶體各處（Heap），無法像陣列一樣用索引直接跳躍，CPU 快取命中率（Cache Hit）低於連續陣列。
                - 尾端插入尋訪開銷：目前 `Chain` 僅記錄 `header`，每次呼叫 `InsertBack` 需從頭尋訪至尾端節點，耗費 $O(k)$ 時間。
            - 未來可改善方向
                - 增設尾指標（`last`）：在 `Chain` 類別中額外維護一個指向最後節點的 `last` 指標，可讓 `InsertBack` 與 `ReturnCircularList` 從 $O(k)$ 瞬間優化為真正的 **$O(1)$**，並使加減法整體複雜度降至嚴格線性 $O(m + n)$。
    - 結論
        - 1. 系統設計與健壯性成就
            - 五階段泛型架構完整落地：依序建構 `ChainNode`、`Chain`、`ChainIterator` 與 `Polynomial` 模板類別，完美分離底層指標操作與高層代數運算。
            - 環狀哨兵與防呆容錯：藉由 `exp = -1` 的首節點環狀設計，搭配 `NewTerm` 與 `operator>>` 的負指數攔截、降冪排序與零項剔除，確保系統在各種邊界輸入下皆穩定運作。
            - 嚴謹記憶體管理與資源回收：遵循 Rule of Three 實作深層複製，並結合 Available-Space List（`av`）實現節點重複利用，杜絕 Double Free 與記憶體洩漏。
        - 2. 理論演算法與功能驗證
            - 全功能運算子重載通過驗證：完整通過亂序輸入、負指數阻擋、加減乘四則運算（`+`、`-`、`*`）、代入求值（`Evaluate`）與深層複製（Copy / `=`）七大測試案例，預期輸出與實際輸出完全一致。
    - 心得討論
        - 1. 從連續陣列到環狀鏈結串列的思維轉換
            - 深刻體會到不同資料結構在「空間連續性」與「動態調整彈性」之間的取捨。
            - 作業二用陣列寫的時候，每次插入新項目或係數變 0 要刪除，都要把後面的資料一格一格往前或往後搬，超級麻煩；這次改用鏈結串列，只要把指標 `link` 重新接一接就搞定了，完全不用搬動資料！而且把尾巴接回 `header` 變成一個圈圈（環狀串列）之後，寫加減法比大小時根本不用擔心指標跑到 `nullptr` 當掉，繞一圈遇到 `-1` 就自動停下來，這個設計真的很聰明。
        - 2. 泛型模板（Template）與迭代器（Iterator）的封裝威力
            - 透過實作 `ChainIterator`，理解到現代 C++ 標準函式庫（STL）將容器與演算法分離的核心精神。
            - 以前寫串列都要一直寫 `curr = curr->link`，一不小心就會指錯地方；這次自己寫了 `ChainIterator` 並重載 `++` 和 `*` 之後，我在寫多項式加法、減法和輸出時，只要寫 `++it` 和 `it->coef` 就好，用起來跟 C++ 內建的容器一模一樣，程式碼變得很乾淨又不容易寫錯。
        - 3. Available-Space List 資源回收池的實戰體悟
            - 實作加分項 `av` 串列時，真正理解到自己管理動態記憶體回收池的價值。
            - 在做多項式乘法的時候，程式會一直產生很多暫存多項式，算完馬上又丟掉。如果每次都跟作業系統要空間（`new`）再還回去（`delete`）會很浪費時間；加了 `av` 回收池之後，用完的節點直接丟進 `av` 串起來，下一輪要用的時候直接拿二手節點出來改數字就好，既省時間又不會忘記釋放記憶體。
        - 4. 邊界條件與防禦性程式設計的重要性
            - 因為本次將首節點的指數設為 `-1` 作為結束訊號，如果允許使用者輸入負數指數就會造成邏輯衝突。
            - 在 `operator>>` 跟 `NewTerm` 加上 `if (e < 0)` 阻擋負數指數並印出錯誤提醒，不僅符合課本規定多項式指數必須是非負整數的定義，也順便保護了我的 `-1` 哨兵節點不被破壞，讓我更懂得在寫程式前先思考「非法輸入」會對內部結構造成什麼影響。
        - 5. 新詞彙的練習
            - `template <class T>`（泛型模板）：以前寫類別只能把型別寫死成 `int` 或 `float`，加了 `template <class T>` 就像做了一個萬用模具，今天題目要整數係數就填 `Polynomial<int>`，哪天要改小數係數只要改成 `Polynomial<float>`，整份程式碼完全不用重寫！
            - `ChainIterator`（迭代器）：迭代器就像是一個專屬的「書籤指標」，幫我站在鏈結串列的某一個節點上，我只要喊一聲 `++it` 它就會自動幫我翻到下一頁，不用我自己去碰底層複雜的指標線路。
            - `Available-Space List`（可用空間串列 / 資源回收池）：這就像是「二手節點資源回收桶」，淘汰下來的節點不急著丟掉還給系統，先用 `av` 指標串在一起存著，下次需要新節點時直接從回收桶拿出來重複利用，省時又環保！
