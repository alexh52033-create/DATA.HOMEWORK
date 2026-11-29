# 41443144
 
作業三：鏈結串列（Chain）、迭代器與環狀多項式（Polynomial）
 
---
 
## 解題說明
 
### 問題描述
 
依序實作下列樣板類別，並完成多項式的程式專題：
 
1. `template <class T> class ChainNode`：節點，存一筆資料與指向下一個節點的指標。
2. `template <class T> class Chain`：單向鏈結串列。
3. `template <class T> class ChainIterator`：用來走訪 Chain，需支援 `Chain<int>::iterator xHere = x.Begin();` 與 `xEnd = x.End();`。
4. `template <class T> class Polynomial`：以「環狀串列 + header 節點」表示整數係數的單變數多項式，每一項是一個節點（coef、exp、link）。
5. Available List（加分項）：用可用空間串列回收節點，加速刪除。
多項式的外部表示法為整數序列 $n, c_1, e_1, c_2, e_2, \dots, c_n, e_n$，其中 $e_1 > e_2 > \dots > e_n$。需要實作下列函式：
 
| 編號 | 函式 | 說明 |
| --- | --- | --- |
| (a) | `operator>>` | 讀入外部表示法，轉成環狀串列 |
| (b) | `operator<<` | 把環狀串列轉回外部表示法輸出 |
| (c) | 拷貝建構子 | 用多項式 a 初始化 `*this` |
| (d) | `operator=` | 把 a 指定給 `*this` |
| (e) | 解構子 | 把所有節點還回可用空間串列 |
| (f) | `operator+` | 回傳 `*this + b` |
| (g) | `operator-` | 回傳 `*this - b` |
| (h) | `operator*` | 回傳 `*this * b` |
| (i) | `Evaluate` | 代入 x 求值 |
 
### 解題策略
 
1. **節點與串列**：`ChainNode` 存 `data` 與 `link`；`Chain` 同時記錄 `first`、`last` 與 `size`，讓 `InsertBack` 不需要從頭走訪，是 $O(1)$。
2. **迭代器**：`ChainIterator` 只包一個節點指標，實作 `*`、`++`、`!=`、`==`。`Begin()` 回傳指向第一個節點的迭代器，`End()` 回傳指向 NULL 的迭代器。
3. **可用空間串列（Available List）**：在 `ChainNode` 裡放一個 `static` 指標 `av`。
   - `GetNode()`：`av` 有節點就拿來用，沒有才 `new`。
   - `RetNode()`：節點不 `delete`，放回 `av`。
   - `RetCircular()`：環狀串列只要改兩個指標，就能把整個環（含 header）一次還回 `av`，是 $O(1)$。
   - `FreeAv()`：程式結束前真正 `delete` 掉 `av` 裡的節點，避免 memory leak。
4. **多項式的資料結構**：每一項用 `Term<T>`（coef、exp）存在 `ChainNode<Term<T>>` 裡，串成環狀串列。header 節點的 `exp = -1`，不存資料；空多項式就是 header 指向自己。
5. **`AddTerm(c, e)` 是核心**：
   - 從 header 後面往下找，直到節點的指數小於或等於 e，所以串列永遠由大到小排序。
   - 指數相同就合併係數，合併後變 0 就移除該節點。
   - 否則插入新節點。係數為 0 的項不會被存進去。
6. **運算子都靠 `AddTerm`**：
   - `+`：複製 `*this`，再把 b 的每一項 `AddTerm` 進去。
   - `-`：和加法一樣，只是係數取負號。
   - `*`：雙層迴圈，係數相乘、指數相加，再交給 `AddTerm`。
7. **拷貝與指定**：拷貝建構子與 `operator=` 共用私有函式 `CopyFrom()`（先清空再逐項複製）；`operator=` 會先檢查 `this != &a`，避免 `x = x` 把自己清掉。
8. **樣板**：`Polynomial<T>` 的 `T` 是係數型別，測試了 `int` 與 `double`。
## 程式實作
 
以下為主要程式碼：
 
```cpp
#include <iostream>
#include <cmath>
#include <sstream>
using namespace std;
 
template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class Polynomial;  
 
// 1.ChainNode
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    template <class U> friend class Polynomial;
private:
    T data;  // 資料
    ChainNode<T>* link;   // 下一個節點
    static ChainNode<T>* av;
public:
    ChainNode(const T& d = T(), ChainNode<T>* l = 0) {
        data = d;
        link = l;
    }
 
    // 要一個新節點：av有節點就拿來用 沒有才new
    static ChainNode<T>* GetNode() {
        ChainNode<T>* x;
        if (av != 0) {
            x = av;
            av = av->link;
        } else {
            x = new ChainNode<T>();
        }
        x->data = T();
        x->link = 0;
        return x;
    }
    // 還回一個節點：不delete放回 av
    static void RetNode(ChainNode<T>* x) {
        x->link = av;
        av = x;
    }
    // 還回整個環狀串列（連 header 一起）只要改兩個指標就好
    static void RetCircular(ChainNode<T>* head) {
        ChainNode<T>* second = head->link;   // header 後面的第一個節點
        head->link = av;   // 環的尾巴（header）接到 av
        av = second;   // av 指向整串的開頭
    }
    // 數一數av裡有幾個節點
    static int AvCount() {
        int n = 0;
        ChainNode<T>* p = av;
        while (p != 0) {
            n++;
            p = p->link;
        }
        return n;
    }
    // 程式結束前，真正delete 掉av裡的節點
    static void FreeAv() {
        while (av != 0) {
            ChainNode<T>* p = av;
            av = av->link;
            delete p;
        }
    }
};
template <class T> ChainNode<T>* ChainNode<T>::av = 0;
 
// 2.Chain
template <class T>
class Chain {
public:
    typedef ChainIterator<T> iterator;
 
    Chain() {
        first = 0;
        last = 0;
        size = 0;
    }
    ~Chain() {
        while (first != 0) DeleteFront();   // 一個一個還回 av
    }
 
    int Size() { return size; }
 
    // 在最前面加入資料
    void InsertFront(const T& e) {
        ChainNode<T>* n = ChainNode<T>::GetNode();
        n->data = e;
        n->link = first;
        first = n;
        if (last == 0) last = n;   // 原本是空的 新節點也是最後一個
        size++;
    }
    // 在最後面加入資料
    void InsertBack(const T& e) {
        ChainNode<T>* n = ChainNode<T>::GetNode();
        n->data = e;
        if (last == 0) first = n; 
        else last->link = n;
        last = n;
        size++;
    }
    // 刪除最前面的資料
    void DeleteFront() {
        if (first == 0) return;
        ChainNode<T>* x = first;
        first = first->link;
        if (first == 0) last = 0;  // 刪完變空的
        ChainNode<T>::RetNode(x);
        size--;
    }
    void Reverse() {
        ChainNode<T>* cur = first;
        ChainNode<T>* prev = 0;
        last = first;   // 反轉後，原本的第一個變成最後一個
        while (cur != 0) {
            ChainNode<T>* next = cur->link;
            cur->link = prev; 
            prev = cur;
            cur = next;
        }
        first = prev;
    }
    // 印出全部資料
    void Print() {
        for (iterator it = Begin(); it != End(); ++it)
            cout << *it << " ";
        cout << endl;
    }
 
    iterator Begin() { return iterator(first); }   // 指向第一個節點
    iterator End() { return iterator(0); }  // 指向最後一個節點的(NULL)
 
private:
    ChainNode<T>* first;
    ChainNode<T>* last;
    int size;
};
 
// 3. ChainIterator
template <class T>
class ChainIterator {
public:
    ChainIterator(ChainNode<T>* p = 0) { current = p; }
 
    T& operator*() { return current->data; }   // *it：取出資料
 
    ChainIterator& operator++() {    // ++it：移到下一個節點
        current = current->link;
        return *this;
    }
    bool operator!=(const ChainIterator& r) const { return current != r.current; }
    bool operator==(const ChainIterator& r) const { return current == r.current; }
 
private:
    ChainNode<T>* current;  // 目前指到哪個節點
};
 
// 4. Polynomial<T>
template <class T>
struct Term {
    T coef;   // 係數
    int exp;  // 指數
    Term(T c = T(), int e = 0) {
        coef = c;
        exp = e;
    }
};
 
template <class T>
class Polynomial {
public:
    typedef ChainNode<Term<T> > Node;
 
    Polynomial() {
        head = Node::GetNode();
        head->data.exp = -1;
        head->link = head;  // 空的多項式 header 指向自己 形成一個環
    }
 
    // (c) Copy Constructor
    Polynomial(const Polynomial& a) {
        head = Node::GetNode();
        head->data.exp = -1;
        head->link = head;
        CopyFrom(a);
    }
 
    // (e) Destructor
    ~Polynomial() {
        Node::RetCircular(head);
    }
 
    // (d) Assignment Operator
    // 先清空自己，再複製 a 的每一項
    Polynomial& operator=(const Polynomial& a) {
        if (this != &a) CopyFrom(a);  // 避免 x = x 把自己清掉
        return *this;
    }
 
    // (a) operator>>
    friend istream& operator>>(istream& is, Polynomial<T>& x) {
        x.Clear();
        int n;
        is >> n;
        for (int i = 0; i < n; i++) {
            T c;
            int e;
            is >> c >> e;
            x.AddTerm(c, e);
        }
        return is;
    }
 
    // (b) operator<<
    //輸出外部表示法 n c1 e1 ... cn en
    friend ostream& operator<<(ostream& os, const Polynomial<T>& x) {
        int n = 0;
        for (Node* p = x.head->link; p != x.head; p = p->link) n++;
        os << n;
        for (Node* p = x.head->link; p != x.head; p = p->link)
            os << " " << p->data.coef << " " << p->data.exp;
        return os;
    }
 
    // (f) operator+
    //建立並回傳 *this + b
    Polynomial operator+(const Polynomial& b) const {
        Polynomial r(*this);
        for (Node* p = b.head->link; p != b.head; p = p->link)
            r.AddTerm(p->data.coef, p->data.exp);
        return r;
    }
 
    // (g) operator-
    //建立並回傳 *this - b
    Polynomial operator-(const Polynomial& b) const {
        Polynomial r(*this);
        for (Node* p = b.head->link; p != b.head; p = p->link)
            r.AddTerm(-p->data.coef, p->data.exp);
        return r;
    }
 
    // (h) operator*
    //建立並回傳*this * b
    Polynomial operator*(const Polynomial& b) const {
        Polynomial r;
        for (Node* pa = head->link; pa != head; pa = pa->link)
            for (Node* pb = b.head->link; pb != b.head; pb = pb->link)
                r.AddTerm(pa->data.coef * pb->data.coef,
                          pa->data.exp + pb->data.exp);
        return r;
    }
 
    // (i) Evaluate
    float Evaluate(float x) const {
        float sum = 0;
        for (Node* p = head->link; p != head; p = p->link)
            sum += p->data.coef * (float)pow(x, p->data.exp);
        return sum;
    }
 
    void AddTerm(T c, int e) {
        Node* prev = head;
        Node* cur = head->link;
        while (cur != head && cur->data.exp > e) {   // 找到 cur 的指數 <= e
            prev = cur;
            cur = cur->link;
        }
        if (cur != head && cur->data.exp == e) {
            cur->data.coef += c;  // 同指數：係數相加
            if (cur->data.coef == T()) {   // 變成 0 就刪掉
                prev->link = cur->link;
                Node::RetNode(cur);
            }
        } else if (c != T()) {
            Node* n = Node::GetNode();   // 沒有同指數：插入新節點
            n->data = Term<T>(c, e);
            n->link = cur;
            prev->link = n;
        }
    }
    void Print() const {
        if (head->link == head) {
            cout << "0" << endl;
            return;
        }
        bool isFirst = true;
        for (Node* p = head->link; p != head; p = p->link) {
            T c = p->data.coef;
            bool negative = (c < T());
            if (negative) c = -c;
            if (isFirst) {
                if (negative) cout << "-";
            } else {
                cout << (negative ? " - " : " + ");
            }
            cout << c << "x^" << p->data.exp;
            isFirst = false;
        }
        cout << endl;
    }
 
private:
    Node* head; // header節點
 
    // 清空(保留 header)節點還回av
    void Clear() {
        Node* p = head->link;
        while (p != head) {
            Node* next = p->link;
            Node::RetNode(p);
            p = next;
        }
        head->link = head;
    }
 
     // 先清空再把a的每一項複製過來
    void CopyFrom(const Polynomial& a) {
        Clear();
        Node* tail = head;
        for (Node* p = a.head->link; p != a.head; p = p->link) {
            Node* n = Node::GetNode();
            n->data = p->data;
            n->link = head;   // 新的最後一個節點接回header
            tail->link = n;
            tail = n;
        }
    }
};
 
// 測試
void TestChain() {
    cout << "測試Chain與ChainIterator:" << endl;
    Chain<int> x;
    x.InsertBack(10);
    x.InsertBack(20);
    x.InsertBack(30);
    x.InsertFront(5);
    cout << "x 的內容: ";
    x.Print();
    cout << "x 的大小: " << x.Size() << endl;
 
    Chain<int>::iterator xHere = x.Begin();
    Chain<int>::iterator xEnd = x.End();
    cout << "用 iterator 走訪: ";
    for (; xHere != xEnd; ++xHere)
        cout << *xHere << " ";
    cout << endl;
 
    x.Reverse();
    cout << "反轉後: ";
    x.Print();
 
    x.DeleteFront();
    cout << "刪除第一筆後: ";
    x.Print();
}
 
void TestAvailableList() {
    cout << "測試Available List:" << endl;
    cout << "測試前av內的節點數: " << ChainNode<int>::AvCount()
         << "（TestChain的節點已被回收到av）" << endl;
    {
        Chain<int> c;
        for (int i = 1; i <= 5; i++) c.InsertBack(i);
        cout << "建立5個節點的Chain後av: " << ChainNode<int>::AvCount() << endl;
    }
    cout << "Chain解構後av: " << ChainNode<int>::AvCount() << endl;
    Chain<int> d;
    d.InsertBack(1);
    d.InsertBack(2);
    cout << "再建立2個節點的Chain後av: " << ChainNode<int>::AvCount() << "（重複使用了回收的節點）" << endl;
}
 
void TestPolynomial() {
    cout << "測試Polynomial<int>:" << endl;
    istringstream in("3 3 14 2 8 1 0   3 8 14 -3 10 10 6");
    Polynomial<int> a, b;
    in >> a >> b;
 
    cout << "A (外部表示法)= " << a << endl;
    cout << "B (外部表示法)= " << b << endl;
    cout << "A (可讀格式)= ";
    a.Print();
    cout << "B (可讀格式)= ";
    b.Print();
 
    Polynomial<int> sum = a + b;
    Polynomial<int> diff = a - b;
    Polynomial<int> prod = a * b;
    cout << "A + B= " << sum << endl;
    cout << "A - B= " << diff << endl;
    cout << "A * B= " << prod << endl;
    cout << "A + B (可讀)= ";
    sum.Print();
    cout << "A - B (可讀)= ";
    diff.Print();
    cout << "A * B (可讀)= ";
    prod.Print();
 
    // 改複製出來的c不應該影響原本的a
    Polynomial<int> c(a);
    c.AddTerm(5, 3);
    cout << "複製A後再加5x^3：copy = " << c << "，原本 A = " << a << endl;
 
    Polynomial<int> d;
    d = b;
    d = d; // 測試自己指定給自己
    cout << "d = B 之後 d = " << d << endl;
    Polynomial<int> e, f;
    e = f = a; // 連續賦值
    cout << "e = f = A 之後 e = " << e << endl;
 
    istringstream in2("3 2 2 3 1 1 0");
    Polynomial<int> p;
    in2 >> p;
    cout << "P = " << p << "，P(2) = " << p.Evaluate(2) << endl;
}
 
void TestPolynomialDouble() {
    cout << "測試Polynomial<double>:" << endl;
    istringstream in("2 1.5 3 2.5 1   3 0.5 3 -2.5 1 4 0");
    Polynomial<double> a, b;
    in >> a >> b;
    Polynomial<double> c = a + b;
    cout << "A + B = " << c << endl;
    cout << "A(2) = " << a.Evaluate(2) << endl;
}
 
void TestDestructor() {
    cout << "測試解構子是否還回av:" << endl;
    int before = ChainNode<Term<int> >::AvCount();
    int during;
    {
        istringstream in("4 1 9 2 7 3 5 4 3");
        Polynomial<int> x;
        in >> x; // 借出 header+4 項共5個節點
        during = ChainNode<Term<int> >::AvCount();
    }
    int after = ChainNode<Term<int> >::AvCount();
    cout << "建立前av= " << before << "，使用中av= " << during
         << "，解構後av= " << after << endl;
}
 
int main() {
    TestChain();
    cout << endl;
    TestAvailableList();
    cout << endl;
    TestPolynomial();
    cout << endl;
    TestPolynomialDouble();
    cout << endl;
    TestDestructor();
 
    // 結束前真正釋放av裡的節點
    ChainNode<int>::FreeAv();
    ChainNode<Term<int> >::FreeAv();
    ChainNode<Term<double> >::FreeAv();
    return 0;
}
```
 
## 效能分析
 
設多項式 $a$ 有 $m$ 項、$b$ 有 $n$ 項。
 
### 時間複雜度：
 
**可用空間串列**
 
| 函式 | 時間複雜度 |
| --- | --- |
| `GetNode`、`RetNode` | $O(1)$ |
| `RetCircular` | $O(1)$（不用走訪整個環） |
| `AvCount`、`FreeAv` | $O(k)$，$k$ 為 `av` 內的節點數 |
 
**Chain 與 ChainIterator**
 
| 函式 | 時間複雜度 |
| --- | --- |
| `InsertFront`、`InsertBack`、`DeleteFront` | $O(1)$ |
| `Reverse`、`Print`、解構子 | $O(n)$ |
| `Begin`、`End`、`*`、`++` | $O(1)$ |
 
**Polynomial**
 
| 函式 | 時間複雜度 | 說明 |
| --- | --- | --- |
| `AddTerm` | $O(m)$ | 最壞要走過整個環 |
| `operator>>` | $O(n^2)$ | 輸入是指數由大到小，每項都插在最後，`AddTerm` 每次要走到尾端 |
| `operator<<` | $O(n)$ | 走訪兩次環 |
| 拷貝建構子、`operator=` | $O(n)$ | 逐項複製 |
| 解構子 | $O(1)$ | 使用 `RetCircular` |
| `operator+`、`operator-` | $O(m + n \times (m + n))$ | 先複製 $m$ 項，再把 $n$ 項各 `AddTerm` 一次 |
| `operator*` | $O((m \times n)^2)$ | 最多產生 $m \times n$ 項，每項 `AddTerm` 最壞要走 $m \times n$ 個節點 |
| `Evaluate` | $O(n)$ | 把 `pow` 視為 $O(1)$ |
 
### 空間複雜度：
 
- 一個 $n$ 項的多項式用 $O(n)$ 個節點（另外多一個 header 節點）。
- `operator+` 的結果最多 $O(m + n)$ 個節點；`operator*` 的結果最多 $O(m \times n)$ 個節點。
- 可用空間串列會保留被回收的節點，所以 `av` 的長度等於歷史上同時使用過的節點數峰值，這些節點到程式結束前由 `FreeAv()` 一次釋放。
## 測試與驗證
 
測試用 `istringstream` 模擬輸入，所以不需要在鍵盤上輸入。
 
```shell
$ g++ main.cpp --std=c++17 -o main.exe
$ .\main.exe
測試Chain與ChainIterator:
x 的內容: 5 10 20 30 
x 的大小: 4
用 iterator 走訪: 5 10 20 30 
反轉後: 30 20 10 5 
刪除第一筆後: 20 10 5 
 
測試Available List:
測試前av內的節點數: 4（TestChain的節點已被回收到av）
建立5個節點的Chain後av: 0
Chain解構後av: 5
再建立2個節點的Chain後av: 3（重複使用了回收的節點）
 
測試Polynomial<int>:
A (外部表示法)= 3 3 14 2 8 1 0
B (外部表示法)= 3 8 14 -3 10 10 6
A (可讀格式)= 3x^14 + 2x^8 + 1x^0
B (可讀格式)= 8x^14 - 3x^10 + 10x^6
A + B= 5 11 14 -3 10 2 8 10 6 1 0
A - B= 5 -5 14 3 10 2 8 -10 6 1 0
A * B= 8 24 28 -9 24 16 22 30 20 -6 18 28 14 -3 10 10 6
A + B (可讀)= 11x^14 - 3x^10 + 2x^8 + 10x^6 + 1x^0
A - B (可讀)= -5x^14 + 3x^10 + 2x^8 - 10x^6 + 1x^0
A * B (可讀)= 24x^28 - 9x^24 + 16x^22 + 30x^20 - 6x^18 + 28x^14 - 3x^10 + 10x^6
複製A後再加5x^3：copy = 4 3 14 2 8 5 3 1 0，原本 A = 3 3 14 2 8 1 0
d = B 之後 d = 3 8 14 -3 10 10 6
e = f = A 之後 e = 3 3 14 2 8 1 0
P = 3 2 2 3 1 1 0，P(2) = 15
 
測試Polynomial<double>:
A + B = 2 2 3 4 0
A(2) = 17
 
測試解構子是否還回av:
建立前av= 50，使用中av= 45，解構後av= 50
```
 
$ 代表使用者在 shell 中的輸入。
 
g++ main.cpp --std=c++17 -o main.exe 是編譯指令。
 
.\main.exe 是執行指令。
 
最後沒有 $ 的部分代表程式實際輸出的結果。
 
**結果驗證**（以 $A = 3x^{14} + 2x^8 + 1$、$B = 8x^{14} - 3x^{10} + 10x^6$ 為例）：
 
| 項目 | 程式輸出 | 手算結果 |
| --- | --- | --- |
| $A + B$ | $11x^{14} - 3x^{10} + 2x^8 + 10x^6 + 1$ | 相同 |
| $A - B$ | $-5x^{14} + 3x^{10} + 2x^8 - 10x^6 + 1$ | 相同 |
| $A \times B$ | 8 項，最高次 $24x^{28}$，最低次 $10x^6$ | 相同 |
| $P(2)$，$P = 2x^2 + 3x + 1$ | 15 | $8 + 6 + 1 = 15$ |
 
其他驗證：
 
| 測試 | 預期 | 結果 |
| --- | --- | --- |
| 拷貝建構子：複製後修改 copy | 原本的 A 不變 | 符合 |
| `d = d`（自己指定給自己） | d 內容不變 | 符合 |
| `e = f = a`（連續賦值） | e、f 都等於 a | 符合 |
| `Polynomial<double>` | 樣板可換型別 | 符合 |
 
題目 (e) 的解構子，由「測試解構子是否還回av」驗證：建立前 `av = 50`，使用中 `av = 45`（借走 header 加 4 項共 5 個節點），解構後回到 `50`。
 
## 效能量測
 
### Available List 回收節點的量測
 
下面的數字都來自上面的程式輸出：
 
| 步驟 | `ChainNode<int>` 的 `av` 節點數 |
| --- | --- |
| 測試前（TestChain 的節點已被回收） | 4 |
| 建立 5 個節點的 Chain 後（先從 `av` 拿，不夠才 `new`） | 0 |
| 該 Chain 解構後 | 5 |
| 再建立 2 個節點的 Chain 後 | 3 |
 
節點被回收後可以直接重複使用，不用再 `new`。
 
### 多項式解構的量測
 
`Polynomial<int>` 的 `av` 節點數是 $50 \to 45 \to 50$，一個有 4 項的多項式（5 個節點）解構後，節點全部回到 `av`，沒有遺失。
 
## 心得討論
 
### 為什麼用環狀串列加 header 節點
 
header 節點不存資料，所以「空多項式」與「有資料的多項式」處理方式一樣，`AddTerm` 與刪除節點時不需要特別判斷是不是第一個節點。最後一個節點接回 header，走訪時只要判斷 `p != head` 就能結束。更重要的是，環狀串列可以用 `RetCircular` 改兩個指標就還回整串節點，解構子從 $O(n)$ 變成 $O(1)$。
 
### 為什麼用 Available List
 
沒有 `av` 時，每次 `AddTerm` 都要 `new`，每次刪除都要 `delete`。多項式乘法會產生與合併很多暫時的項，反覆 `new` 與 `delete` 很浪費。使用 `av` 之後，只有在 `av` 空了才真的 `new`，節點可以重複使用。因為 `av` 是 `static` 成員，每種型別各有一份（`ChainNode<int>`、`ChainNode<Term<int>>`、`ChainNode<Term<double>>` 是不同的類別），所以 `main` 結束前要對三種型別各呼叫一次 `FreeAv()`。
 
### 實作時要注意的地方
 
- **樣板的 friend 寫法**：`Polynomial` 是樣板，`ChainNode` 要用 `template <class U> friend class Polynomial;` 才能讓所有 `Polynomial<T>` 存取私有成員。
- **係數變 0 要移除**：例如 $3x^2$ 與 $-3x^2$ 相加後，節點要刪掉，不然串列裡會留著係數為 0 的項，輸出會錯。`AddTerm` 把這件事統一處理。
- **自己指定給自己**：`CopyFrom()` 會先清空自己，如果 `x = x` 不檢查，資料會全部消失。
- **深層複製**：沒有寫拷貝建構子的話，兩個多項式會共用同一個環，解構時同一批節點會被還回 `av` 兩次，`av` 會形成錯誤的環。
### 與題目簽名的差異
 
題目 (d) 寫的是 `const Polynomial& operator=(const Polynomial& a) const`，我的實作是一般的 `Polynomial& operator=(const Polynomial& a)`。因為指定運算子必須修改 `*this`，一般寫法不加 `const`，而且回傳非 `const` 的參考，才能繼續使用 `e = f = a` 這類寫法。行為與題目要求相同。
 
### 可以改進的地方
 
`operator>>` 目前每一項都呼叫 `AddTerm`，輸入是由大到小時每次都要走到尾端，總共是 $O(n^2)$。可以改成記錄尾端指標，直接接在最後面，降到 $O(n)$，但這樣就要假設使用者一定照規定的順序輸入。我選擇保留 `AddTerm`，因為它即使輸入順序錯誤或指數重複也能得到正確的結果。
 
