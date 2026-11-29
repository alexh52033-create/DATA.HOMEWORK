# 41443144
 
作業三：Chain、Polynomial
 
---
 
## 解題說明

### 問題描述

用樣板類別ChainNode、Chain、ChainIterator 實作鏈結串列，並用環狀串列做多項式類別 Polynomial。每一項存係數與指數，節點回收改走Available List（加分）。

Polynomial 需支援輸入輸出（>>、<<）、複製建構子、指定運算子（=）、解構子、加減乘（+、-、*）與代入求值。外部輸入格式為 n, c1, e1, c2, e2, ..., cn, en，指數由大到小。

### 解題策略

1. ChainNode放data和link，並用static指標av串起可用空間：需要節點先從av拿，沒有才new；回收時放回av，不直接delete。
2. Chain額外存 last 和size，InsertBack 就不用每次從頭走到底。
3. ChainIterator存目前節點指標，Begin() 指到首節點，End()為 NULL，++往後移一格。
4. Polynomial節點資料為Term（係數、指數），採環狀串列並設header指數為-1；空多項式時header->link 指回自己。
5. 新增與合併統一走AddTerm：依指數由大到小找插入點，指數相同就加係數，相加為0就移除節點。
   - 加法：複製一份 *this，再把b逐項AddTerm進去。
   - 減法：概念同加法，把b的係數取負號再加。
   - 乘法：兩層迴圈把係數相乘、指數相加，結果用AddTerm塞回去。
6. 複製建構子與operator=共用CopyFrom（先清掉舊資料再複製），operator= 一開始先擋掉自我賦值（this == &rhs）。
7. 解構子呼叫RetCircular，直接改指標把整個環接回av，不用一個一個節點慢慢還。
8. Polynomial設為樣板類別，測試同時跑了int跟double。


## 程式實作

 ### 1. ChainNode、Available List

```cpp
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    template <class U> friend class Polynomial;
private:
    T data;
    ChainNode<T>* link;
    static ChainNode<T>* av;
public:
    ChainNode(const T& d = T(), ChainNode<T>* l = 0) {
        data = d;
        link = l;
    }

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

    static void RetNode(ChainNode<T>* x) {
        x->link = av;
        av = x;
    }

    static void RetCircular(ChainNode<T>* head) {
        ChainNode<T>* second = head->link;
        head->link = av;
        av = second;
    }

    static void FreeAv() {
        while (av != 0) {
            ChainNode<T>* p = av;
            av = av->link;
            delete p;
        }
    }
};
template <class T> ChainNode<T>* ChainNode<T>::av = 0;
```

### 2. Chain、ChainIterator
```cpp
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
        while (first != 0) DeleteFront();
    }

    int Size() { return size; }

    void InsertFront(const T& e) {
        ChainNode<T>* n = ChainNode<T>::GetNode();
        n->data = e;
        n->link = first;
        first = n;
        if (last == 0) last = n;
        size++;
    }

    void InsertBack(const T& e) {
        ChainNode<T>* n = ChainNode<T>::GetNode();
        n->data = e;
        if (last == 0) first = n;
        else last->link = n;
        last = n;
        size++;
    }

    void DeleteFront() {
        if (first == 0) return;
        ChainNode<T>* x = first;
        first = first->link;
        if (first == 0) last = 0;
        ChainNode<T>::RetNode(x);
        size--;
    }

    void Reverse() {
        ChainNode<T>* cur = first;
        ChainNode<T>* prev = 0;
        last = first;
        while (cur != 0) {
            ChainNode<T>* next = cur->link;
            cur->link = prev;
            prev = cur;
            cur = next;
        }
        first = prev;
    }

    iterator Begin() { return iterator(first); }
    iterator End() { return iterator(0); }

private:
    ChainNode<T>* first;
    ChainNode<T>* last;
    int size;
};

template <class T>
class ChainIterator {
public:
    ChainIterator(ChainNode<T>* p = 0) { current = p; }
    T& operator*() { return current->data; }
    ChainIterator& operator++() {
        current = current->link;
        return *this;
    }
    bool operator!=(const ChainIterator& r) const { return current != r.current; }
    bool operator==(const ChainIterator& r) const { return current == r.current; }
private:
    ChainNode<T>* current;
};
```

### 3. Term、Polynomial
```cpp
template <class T>
struct Term {
    T coef;
    int exp;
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
        head->link = head;
    }

    Polynomial(const Polynomial& a) {
        head = Node::GetNode();
        head->data.exp = -1;
        head->link = head;
        CopyFrom(a);
    }

    ~Polynomial() {
        Node::RetCircular(head);
    }

    Polynomial& operator=(const Polynomial& a) {
        if (this != &a) CopyFrom(a);
        return *this;
    }

private:
    Node* head;

    void Clear() {
        Node* p = head->link;
        while (p != head) {
            Node* next = p->link;
            Node::RetNode(p);
            p = next;
        }
        head->link = head;
    }

    void CopyFrom(const Polynomial& a) {
        Clear();
        Node* tail = head;
        for (Node* p = a.head->link; p != a.head; p = p->link) {
            Node* n = Node::GetNode();
            n->data = p->data;
            n->link = head;
            tail->link = n;
            tail = n;
        }
    }
};
```

### 4. Polynomial運算、輸入輸出求值
```cpp
void AddTerm(T c, int e) {
        Node* prev = head;
        Node* cur = head->link;
        while (cur != head && cur->data.exp > e) {
            prev = cur;
            cur = cur->link;
        }
        if (cur != head && cur->data.exp == e) {
            cur->data.coef += c;
            if (cur->data.coef == T()) {
                prev->link = cur->link;
                Node::RetNode(cur);
            }
        } else if (c != T()) {
            Node* n = Node::GetNode();
            n->data = Term<T>(c, e);
            n->link = cur;
            prev->link = n;
        }
    }

    Polynomial operator+(const Polynomial& b) const {
        Polynomial r(*this);
        for (Node* p = b.head->link; p != b.head; p = p->link)
            r.AddTerm(p->data.coef, p->data.exp);
        return r;
    }

    Polynomial operator-(const Polynomial& b) const {
        Polynomial r(*this);
        for (Node* p = b.head->link; p != b.head; p = p->link)
            r.AddTerm(-p->data.coef, p->data.exp);
        return r;
    }

    Polynomial operator*(const Polynomial& b) const {
        Polynomial r;
        for (Node* pa = head->link; pa != head; pa = pa->link)
            for (Node* pb = b.head->link; pb != b.head; pb = pb->link)
                r.AddTerm(pa->data.coef * pb->data.coef,
                          pa->data.exp + pb->data.exp);
        return r;
    }

    float Evaluate(float x) const {
        float sum = 0;
        for (Node* p = head->link; p != head; p = p->link)
            sum += p->data.coef * (float)pow(x, p->data.exp);
        return sum;
    }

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

    friend ostream& operator<<(ostream& os, const Polynomial<T>& x) {
        int n = 0;
        for (Node* p = x.head->link; p != x.head; p = p->link) n++;
        os << n;
        for (Node* p = x.head->link; p != x.head; p = p->link)
            os << " " << p->data.coef << " " << p->data.exp;
        return os;
    }
```

### 5. 主程式與測試呼叫片段
```cpp
int main() {
    TestChain();
    TestAvailableList();
    TestPolynomial();
    TestPolynomialDouble();
    TestDestructor();

    ChainNode<int>::FreeAv();
    ChainNode<Term<int> >::FreeAv();
    ChainNode<Term<double> >::FreeAv();
    return 0;
}
```

## 效能分析

假設多項式 a 有 $m$ 項、b 有 $n$ 項，Chain 有 $n$ 個節點，av 裡有 $k$ 個節點。

### 時間複雜度：

**GetNode、RetNode：** $O(1)$ ，只改幾個指標。

**RetCircular：** $O(1)$ ，只改兩個指標就把整個環接回 av，不用繞一圈。

**AvCount、FreeAv：** $O(k)$ ，要走過 av 裡的每個節點。

**InsertFront、InsertBack、DeleteFront：** $O(1)$ ，因為有記錄 first 和 last。

**Reverse、Print、Chain 解構子：** $O(n)$ ，要走過全部節點。

**迭代器 ++、*、Begin、End：** $O(1)$ ，只是取值或移到下一個節點。

**AddTerm：** $O(m)$ ，最壞要從 header 走到串列尾巴。

**輸入 >> ：** $O(n^2)$ ，指數由大到小輸入時，每一項都要走到尾端， $n$ 項呼叫 $n$ 次 AddTerm。

**輸出 <<：** $O(n)$ ，走過環狀串列兩次。

**複製建構子、operator= ：** $O(n)$ ，逐項複製。

**Polynomial 解構子：** $O(1)$ ，用 RetCircular 一次還回整串。

**加法、減法：** $O(m + n \times (m + n))$ ，先複製 a 的 $m$ 項，再把 b 的 $n$ 項各丟進 AddTerm，結果最多 $m + n$ 項。

**乘法：** $O((m \times n)^2)$ ，雙層迴圈產生 $m \times n$ 個乘積，每個都呼叫 AddTerm，結果最多 $m \times n$ 項。

**求值：** $O(n)$ ，走過每一項計算，把 pow 當成 $O(1)$。

加法如果用兩個已排序串列合併的做法，可以降到 $O(m + n)$。我統一用 AddTerm，寫起來比較簡單，輸入順序沒排好或有重複指數也能算對。

### 空間複雜度：

**Polynomial：** $O(n)$ ，  $n$  項用 $n$ 個節點，再加一個header節點。加減法的結果最多 $O(m + n)$ 項，乘法的結果最多 $O(m \times n)$ 項。

**Available List：** 回收的節點放進av，不直接 delete，所以av會留著用過的節點，最多到同時使用中的節點峰值，程式結束前由FreeAv一次釋放。

## 測試與驗證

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

### 驗證說明

先拿 $A = 3x^{14} + 2x^8 + 1$ 跟 $B = 8x^{14} - 3x^{10} + 10x^6$ 測試：

**加法：** $x^{14}$ 合併成 $3 + 8 = 11$，其他項直接併進去，得到 $11x^{14} - 3x^{10} + 2x^8 + 10x^6 + 1$，跟輸出對得上。

**減法：** $x^{14}$ 變成 $3 - 8 = -5$，$B$ 的其他項正負號反過來，結果 $-5x^{14} + 3x^{10} + 2x^8 - 10x^6 + 1$，也對得上。

**乘法：** 原本 $3 \times 3 = 9$ 乘積裡， $2x^8 \cdot 10x^6$ 和 $1 \cdot 8x^{14}$ 指數都是 $14$，合併成 $28x^{14}$，所以剩下 $8$ 項，結果跟輸出一樣。

**代入求值：** $P = 2x^2 + 3x + 1$ 代 $x = 2$ 是 $8 + 6 + 1 = 15$，輸出也是 15。

其他幾項測下來也都正常：

**拷貝建構子：** 複製 $A$ 出來後加 $5x^3$，copy多了一項但原本的 $A$ 沒變，代表兩邊是分開的，沒有共用同一串節點。

**指定運算子：** d = d 跑完d還在，沒有因為自我賦值被洗掉；e = f = a連續指定也都有拿到 $A$ 的內容。

**Polynomial<double>：** $A = 1.5x^3 + 2.5x$ 、 $B = 0.5x^3 - 2.5x + 4$ 相加時， $x$ 項係數剛好消掉變成 $0$，有順利把那項拿掉，最後剩 $2x^3 + 4$ ； $A(2) = 12 + 5 = 17$ 也沒問題。


**Available List 與解構子:** Chain解構後av從0變5，接著建了 $2$ 個節點的 Chain 變成3，表示回收的節點確實有被拿回來重複用；另外一個 $4$ 項的多項式（加header共 $5$ 個節點）在建立期間 av 從50扣到45，解構後又回到50，節點都有還回去。


## 申論及開發報告

### 資料結構的選擇

Chain同時記錄first和last，這樣InsertBack不用從頭走到尾 三個類別都做成樣板，同一份程式可以存int，也能讓Polynomial的係數換成double。

環狀串列與Available List加一個不存資料的header節點，空串列跟有資料的串列操作方式就能統一，不用特別處理第一個節點是誰 尾端接回header後，走訪只要看 p != head就行。搭配RetCircular只要改兩個指標就能把整串還給av，解構直接變成 $O(1)$ 。另外av是各樣板型別分開算的，int、Term<int>、Term<double>各有一份，結束前要分開呼叫FreeAv。

### 問題與處理

**問題：** 係數相加變為0如果沒刪掉，輸出時會多出0x^2這類多餘項；另外沒寫拷貝建構子的話，兩個多項式共用同一串節點，解構時同一批節點被RetCircular還兩次，av就會亂掉。

**處理方法：** 在AddTerm裡順便把係數變0的節點還回 av ，加、減、乘和輸入都共用它 拷貝建構子和operator=則都走CopyFrom逐項複製，並擋掉this != &a避免自己指定給自己時被清掉。

### 優化方案與限制

**優化方案：** 輸入 >> 若指數已排好，記尾端指標直接接可以從 $O(n^2)$ 降到 $O(n)$；加減法改雙指標合併可到 $O(m + n)$；乘法先算單項乘整個多項式再合併，也能比每項都跑AddTerm快很多 算值則可改Horner法減少呼叫pow。不過目前統一用AddTerm最單純，輸入沒排好或有重複指數也能算對。

**限制：** Chain 沒寫拷貝建構子（本作業未用到複製Chain），ChainIterator也只實作夠用的前置++與基本比對，沒有後置++、->或const版本。
