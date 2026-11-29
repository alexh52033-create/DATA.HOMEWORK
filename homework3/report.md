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

## 程式實作

下面貼的是Chain、Polynomial的相關類別，主測試跟main。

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
 
