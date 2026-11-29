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

假設多項式a有$m$項、b有$n$項，Chain有$n$個節點。

### 時間複雜度：

**Available List**：GetNode、RetNode、RetCircular 都是 $O(1)$。RetCircular 只要改兩個指標就能把整個環接回去，不用繞一圈。AvCount 和 FreeAv 要走過 av 裡的節點，假設 av 有 $k$ 個節點，就是 $O(k)$。

**Chain 與 ChainIterator**：因為有留first跟 last，InsertFront、InsertBack、DeleteFront 都是 $O(1)$。Reverse、Print 和解構子要走過全部節點，所以是 $O(n)$。迭代器取值的*、往下走的 ++、Begin 跟End都是$O(1)$。

**Polynomial**：

- AddTerm：最壞要從header走到尾巴，所以是 $O(m)$（假設目前串列長度約 $m$）。
- 輸入 `>>`：如果輸入的指數已經照大小排好，每次插新項都要走到尾端，$n$ 項跑 $n$ 次 AddTerm，最壞會到 $O(n^2)$。
- 輸出 `<<`：要走過環狀串列兩次，是 $O(n)$。
- 拷貝建構子、`operator=`：逐項把節點複製過來，是 $O(n)$。
- 解構子：直接呼叫 RetCircular 一次還整串，是 $O(1)$。
- 加法、減法：先複製 a 的 $m$ 項，再把 b 的 $n$ 項各自丟進 AddTerm，最壞情況下串列長度會到 $m + n$，所以是 $O(m + n \times (m + n))$。
- 乘法：外層走 a 的 $m$ 項、內層走 b 的 $n$ 項，共 $m \times n$ 次乘積，每次都呼叫 AddTerm 放進結果（結果最多 $m \times n$ 項），最壞會到 $O((m \times n)^2)$。
- Evaluate：走過每一項算值，把次方計算當成 $O(1)$ 看的話是 $O(n)$。

其實加法如果用類似兩個已排序串列合併的做法，可以壓到 $O(m + n)$。不過我全部統一走 AddTerm，寫起來比較直覺，就算輸入順序沒排好或有重複指數也能照樣算對。

### 空間複雜度：

一個 $n$ 項的多項式會用掉 $O(n)$ 個節點，外加一個 header 節點。加法和減法結果最多 $O(m + n)$ 項，乘法結果最多 $O(m \times n)$ 項。

因為回收節點時先放進 av 而不直接 delete，av 裡會留著之前用過的節點，長度最多到同時使用中的節點峰值，最後結束時再由 FreeAv 一起釋放。
