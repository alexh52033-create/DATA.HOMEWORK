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
        if (last == 0) last = n;     // 原本是空的 新節點也是最後一個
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
        if (first == 0) last = 0;    // 刪完變空的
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

     // 先清空 再把a的每一項複製過來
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
    cout << "再建立2個節點的Chain後av: " << ChainNode<int>::AvCount() << "(重複使用了回收的節點）" << endl;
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
