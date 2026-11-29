# 41443144
 
作業三：Chain、Polynomial
 
---
 
## 解題說明

### 問題描述

用樣板類別ChainNode、Chain、ChainIterator 實作鏈結串列，並用環狀串列做多項式類別 Polynomial。每一項存係數與指數，節點回收改走 Available List（加分項目）。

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

完整程式碼（含所有測試函式）也放在 `src/main.cpp`，下面貼的是 Chain 相關類別、Polynomial 類別，以及主要的測試與 main。

### 1. ChainNode、Chain、ChainIterator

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
    template <class U> friend class Polynomial;   // Polynomial 也是樣板，friend 要這樣寫
private:
    T data;  // 資料
    ChainNode<T>* link;   // 下一個節點
    static ChainNode<T>* av;   // 可用空間串列的開頭，同一種型別共用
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
        ChainNode<T>* n =
 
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
 
