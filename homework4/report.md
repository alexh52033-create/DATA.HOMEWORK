# 41443144

作業四：稀疏矩陣（鏈結串列）

---

## 解題說明

### 問題描述

這次要用鏈結串列做一套稀疏矩陣的運算系統（第 8 題），而且第 6 題列出的函式都要有：輸入、輸出、複製建構子、指定運算子、解構子、加法、減法、乘法和轉置。

輸入的第一行是「列數 行數」，後面每一行是一組「列 行 值」，索引從 0 開始，要照列的順序排，同一列裡再照行的順序排，讀到檔案結尾或空白行就結束。

### 解題策略

1. 只存不是 0 的元素，每個節點有 down 和 right 兩個指標，同時掛在某一列和某一行的環狀串列上。
2. 第 i 列跟第 i 行共用一個首節點，首節點之間用 next 串起來，數量是列數和行數裡比較大的那個。
3. 另外有一個 headnode，記錄列數、行數和非零項數。
4. 不用的節點先收到可用空間串列 av，要用的時候先從 av 拿，沒有才 new。
5. 用 Builder 類別記住每一列、每一行的尾巴，這樣新增一項很快。
6. 加減法是兩個指標一列一列合併，乘法是用一個暫存陣列把整列的結果加起來，轉置就一行一行走過去。

拿測試用的矩陣 A 畫出來大概像這樣（直線是 down，橫線是 right，加號只是線交叉，沒有連在一起）：

~~~text
                  H0            H1            H2
                   |             |             |
                   v             |             v
H0 -----------> (0,0,1) ---------+--------> (0,2,2) ---> 回 H0
                   |             v             |
H1 ----------------+--------> (1,1,3) ---------+-------> 回 H1
                   v             |             |
H2 -----------> (2,0,4) ---------+-------------+-------> 回 H2
                   |             |             |
                   v             v             v
                 回 H0         回 H1         回 H2
~~~

左邊和上面的 H0、H1、H2 是同一組首節點，它們再用 next 串成 headnode → H0 → H1 → H2 → headnode。

## 程式實作

完整程式放在 src/main.cpp，下面照功能分段。

### 1. 節點與類別宣告

~~~cpp
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

struct Triple {
    int row, col, value;
};

struct MatrixNode {
    MatrixNode *down;        // 同一行(column)的下一個節點
    MatrixNode *right;       // 同一列(row)的下一個節點
    bool head;               // true 表示串列首節點
    union {
        MatrixNode *next;    // 首節點使用: 下一個首節點
        Triple triple;       // 非零元素與矩陣首節點使用
    };
};

class Matrix {
    friend istream &operator>>(istream &is, Matrix &m);
    friend ostream &operator<<(ostream &os, const Matrix &m);

public:
    Matrix();                                    // 0 x 0 矩陣
    Matrix(const Matrix &a);                     // (c) 複製建構子
    const Matrix &operator=(const Matrix &a);    // (d) 指定運算子
    ~Matrix();                                   // (e) 解構子

    Matrix operator+(const Matrix &b) const;     // (f)
    Matrix operator-(const Matrix &b) const;     // (g)
    Matrix operator*(const Matrix &b) const;     // (h)
    Matrix Transpose() const;                    // (i)

    static void ReleaseAvailable();              // 程式結束前釋放可用空間串列

private:
    class Builder;                               // 依列優先順序建立矩陣

    MatrixNode *headnode;                        // 記錄列數、行數、非零項數
    static MatrixNode *av;                       // 可用空間串列 (以 right 串接)

    static MatrixNode *GetNode();
    MatrixNode **RowHeaders() const;             // 回傳首節點指標陣列
    void Swap(Matrix &other);
    Matrix Combine(const Matrix &b, int sign) const;
};
~~~

### 2. 可用空間串列

~~~cpp
MatrixNode *Matrix::av = 0;

// ---------- 可用空間串列 ----------

MatrixNode *Matrix::GetNode() {
    if (av == 0) return new MatrixNode;
    MatrixNode *x = av;
    av = av->right;
    return x;
}

void Matrix::ReleaseAvailable() {
    while (av != 0) {
        MatrixNode *x = av;
        av = av->right;
        delete x;
    }
}
~~~

### 3. Builder

~~~cpp
// 先建立首節點，再依「列遞增、同列中行遞增」的順序加入非零項。
// 任何時刻串列都保持環狀，因此中途放棄也能正確解構。
class Matrix::Builder {
public:
    Builder(Matrix &m, int rows, int cols) : matrix(m) {
        int d = rows > cols ? rows : cols;
        rowTail = new MatrixNode *[d];
        colTail = new MatrixNode *[d];

        MatrixNode *h = m.headnode;
        h->triple.row = rows;
        h->triple.col = cols;
        h->triple.value = 0;

        MatrixNode *previous = 0;
        for (int i = 0; i < d; i++) {
            MatrixNode *x = GetNode();
            x->head = true;
            x->right = x->down = x;
            x->next = h;                 // 最後一個首節點的 next 指回 headnode
            if (previous == 0) h->right = x;
            else previous->next = x;
            previous = x;
            rowTail[i] = colTail[i] = x;
        }
    }

    ~Builder() {
        delete[] rowTail;
        delete[] colTail;
    }

    void Append(int row, int col, int value) {
        if (value == 0) return;          // 不儲存零
        MatrixNode *x = GetNode();
        x->head = false;
        x->triple.row = row;
        x->triple.col = col;
        x->triple.value = value;

        x->right = rowTail[row]->right;  // 接到列串列尾端
        rowTail[row]->right = x;
        rowTail[row] = x;

        x->down = colTail[col]->down;    // 接到行串列尾端
        colTail[col]->down = x;
        colTail[col] = x;

        matrix.headnode->triple.value++;
    }

private:
    Builder(const Builder &);            // 禁止複製
    Builder &operator=(const Builder &);

    Matrix &matrix;
    MatrixNode **rowTail;
    MatrixNode **colTail;
};
~~~

### 4. 建構、指定與解構

~~~cpp
// headnode (head = false): 矩陣入口，記錄列數、行數、非零項數。
// 首節點   (head = true) : 第 i 列與第 i 行共用的環狀串列起點。
// av 由所有 Matrix 共用：解構時節點歸還到 av，之後可重複使用，
// 直到呼叫 ReleaseAvailable() 才真正 delete。
Matrix::Matrix() {
    headnode = GetNode();
    headnode->head = false;
    headnode->right = headnode->down = headnode;
    headnode->triple.row = headnode->triple.col = headnode->triple.value = 0;
}

Matrix::Matrix(const Matrix &a) : Matrix() {
    int rows = a.headnode->triple.row;
    Builder builder(*this, rows, a.headnode->triple.col);
    MatrixNode *h = a.headnode->right;
    for (int i = 0; i < rows; i++, h = h->next)
        for (MatrixNode *p = h->right; p != h; p = p->right)
            builder.Append(i, p->triple.col, p->triple.value);
}

const Matrix &Matrix::operator=(const Matrix &a) {
    if (this != &a) {
        Matrix copy(a);
        Swap(copy);                      // 舊節點由 copy 的解構子回收
    }
    return *this;
}

// first -> ... -> last -> x (首節點)。令 x->right = av、av = first，
// 整條列 (含首節點 x) 就接回 av，不需尋找 last。
Matrix::~Matrix() {
    MatrixNode *x = headnode->right;
    headnode->right = av;
    av = headnode;
    while (x != headnode) {              // 每次回收一整條列串列
        MatrixNode *first = x->right;
        x->right = av;
        av = first;
        x = x->next;
    }
}

void Matrix::Swap(Matrix &other) {
    MatrixNode *t = headnode;
    headnode = other.headnode;
    other.headnode = t;
}

MatrixNode **Matrix::RowHeaders() const {
    int d = headnode->triple.row > headnode->triple.col
                ? headnode->triple.row : headnode->triple.col;
    MatrixNode **headers = new MatrixNode *[d];
    MatrixNode *h = headnode->right;
    for (int i = 0; i < d; i++, h = h->next) headers[i] = h;
    return headers;
}
~~~

### 5. 輸入與輸出

~~~cpp
// 讀入下一行並解析 count 個整數；多出內容視為格式錯誤。
static bool ParseLine(const string &line, int *out, int count) {
    istringstream ss(line);
    for (int i = 0; i < count; i++)
        if (!(ss >> out[i])) return false;
    string extra;
    return !(ss >> extra);
}

static bool IsBlank(const string &line) {
    return line.find_first_not_of(" \t\r") == string::npos;
}

// 格式: 第一行「列數 行數」，之後每行「列 行 值」(索引從 0 開始)，
// 直到檔案結束或空白行。格式錯誤時設定 failbit，m 保持不變。
istream &operator>>(istream &is, Matrix &m) {
    string line;
    do {
        if (!getline(is, line)) return is;
    } while (IsBlank(line));

    int size[2];
    if (!ParseLine(line, size, 2) || size[0] < 0 || size[1] < 0) {
        is.setstate(ios::failbit);
        return is;
    }

    Matrix result;
    Matrix::Builder builder(result, size[0], size[1]);
    int lastRow = -1, lastCol = -1;

    while (getline(is, line) && !IsBlank(line)) {
        int t[3];
        bool ok = ParseLine(line, t, 3) &&
                  t[0] >= 0 && t[0] < size[0] &&
                  t[1] >= 0 && t[1] < size[1] &&
                  (t[0] > lastRow || (t[0] == lastRow && t[1] > lastCol));
        if (!ok) {
            is.setstate(ios::failbit);
            return is;
        }
        builder.Append(t[0], t[1], t[2]);
        lastRow = t[0];
        lastCol = t[1];
    }

    if (is.eof()) is.clear(ios::eofbit); // 讀到檔尾屬於正常結束
    m.Swap(result);
    return is;
}

// 輸出格式與輸入相同，依列、行順序排列。
ostream &operator<<(ostream &os, const Matrix &m) {
    int rows = m.headnode->triple.row;
    os << rows << ' ' << m.headnode->triple.col << '\n';
    MatrixNode *h = m.headnode->right;
    for (int i = 0; i < rows; i++, h = h->next)
        for (MatrixNode *p = h->right; p != h; p = p->right)
            os << i << ' ' << p->triple.col << ' ' << p->triple.value << '\n';
    return os;
}
~~~

### 6. 加減乘與轉置

~~~cpp
// 逐列合併兩個串列；sign 為 1 做加法，-1 做減法。
Matrix Matrix::Combine(const Matrix &b, int sign) const {
    int rows = headnode->triple.row;
    int cols = headnode->triple.col;
    if (rows != b.headnode->triple.row || cols != b.headnode->triple.col)
        throw "dimension mismatch";

    Matrix result;
    Builder builder(result, rows, cols);
    MatrixNode *ha = headnode->right;
    MatrixNode *hb = b.headnode->right;

    for (int i = 0; i < rows; i++, ha = ha->next, hb = hb->next) {
        MatrixNode *p = ha->right;
        MatrixNode *q = hb->right;
        while (p != ha || q != hb) {
            if (q == hb || (p != ha && p->triple.col < q->triple.col)) {
                builder.Append(i, p->triple.col, p->triple.value);
                p = p->right;
            } else if (p == ha || q->triple.col < p->triple.col) {
                builder.Append(i, q->triple.col, sign * q->triple.value);
                q = q->right;
            } else {
                builder.Append(i, p->triple.col,
                               p->triple.value + sign * q->triple.value);
                p = p->right;
                q = q->right;
            }
        }
    }
    return result;
}

Matrix Matrix::operator+(const Matrix &b) const {
    return Combine(b, 1);
}

Matrix Matrix::operator-(const Matrix &b) const {
    return Combine(b, -1);
}

// A 的第 i 列每個非零項 a(i,k)，乘上 B 的第 k 列，累加到暫存陣列。
Matrix Matrix::operator*(const Matrix &b) const {
    int rows = headnode->triple.row;
    int cols = b.headnode->triple.col;
    if (headnode->triple.col != b.headnode->triple.row)
        throw "dimension mismatch";

    Matrix result;
    Builder builder(result, rows, cols);
    MatrixNode **bRows = b.RowHeaders();
    int *sum = new int[cols]();

    MatrixNode *ha = headnode->right;
    for (int i = 0; i < rows; i++, ha = ha->next) {
        if (ha->right == ha) continue;   // 空列的乘積必為零
        for (MatrixNode *p = ha->right; p != ha; p = p->right) {
            MatrixNode *hb = bRows[p->triple.col];
            for (MatrixNode *q = hb->right; q != hb; q = q->right)
                sum[q->triple.col] += p->triple.value * q->triple.value;
        }
        for (int j = 0; j < cols; j++) {
            builder.Append(i, j, sum[j]);
            sum[j] = 0;
        }
    }

    delete[] sum;
    delete[] bRows;
    return result;
}

// 依序走訪每一行串列，即為轉置矩陣的列優先順序。
Matrix Matrix::Transpose() const {
    int cols = headnode->triple.col;
    Matrix result;
    Builder builder(result, cols, headnode->triple.row);
    MatrixNode *h = headnode->right;
    for (int j = 0; j < cols; j++, h = h->next)
        for (MatrixNode *p = h->down; p != h; p = p->down)
            builder.Append(j, p->triple.row, p->triple.value);
    return result;
}
~~~

### 7. 測試與主程式

~~~cpp
static void Run(const Matrix &a, const Matrix &b) {
    cout << "[A]\n" << a << "[B]\n" << b;
    cout << "[A+B]\n" << a + b;
    cout << "[A-B]\n" << a - b;
    cout << "[A*B]\n" << a * b;
    cout << "[Transpose(A)]\n" << a.Transpose();

    Matrix copy(a);
    cout << "[Copy of A]\n" << copy;

    Matrix assigned;
    assigned = b;
    cout << "[Assigned B]\n" << assigned;

    Matrix c;                          // 0 x 0，用來測試維度不符
    try { a + c; }
    catch (const char *e) { cout << "[A+C] " << e << '\n'; }
}

int main() {
    {
        istringstream inA("3 3\n0 0 1\n0 2 2\n1 1 3\n2 0 4\n");
        istringstream inB("3 3\n0 0 5\n0 2 -2\n1 0 6\n2 2 7\n");
        Matrix a, b;
        inA >> a;
        inB >> b;
        Run(a, b);

        istringstream bad("2 2\n0 5 1\n");   // 行索引超出範圍
        Matrix m;
        if (!(bad >> m)) cout << "[Bad input] rejected\n";
    }
    Matrix::ReleaseAvailable();
    return 0;
}
~~~

## 效能分析

假設矩陣是 $m \times n$ ，非零項有 $t$ 個， $d$ 是 $m$ 和 $n$ 裡比較大的那個，av 裡有 $k$ 個節點。

### 時間複雜度：

**GetNode：** $O(1)$ ，只改幾個指標，或是 new 一個節點。

**ReleaseAvailable：** $O(k)$ ，要把 av 裡的節點一個一個刪掉。

**Builder 建立：** $O(d)$ ，先把 $d$ 個首節點串好。

**Append：** $O(1)$ ，因為有記住每列每行的尾巴，直接接上去就好。

**輸入 >>：** $O(d + t)$ ，建好首節點之後，每一項只要接一次（假設每行長度差不多）。

**輸出 <<：** $O(m + t)$ ，一列一列走過去。

**複製建構子：** $O(d + t)$ ，逐項複製。

**指定運算子 =：** $O(d + t + d')$ ，先複製一份再把舊的回收， $d'$ 是舊矩陣的 $d$ 。

**解構子：** $O(d)$ ，每一列整串直接接回 av，不用一個一個走。

**加法、減法：** $O(d + t_A + t_B)$ ，兩邊本來就排好了，像合併一樣走一次就好。

**乘法：** 最多 $O(m + n + p + r \cdot p + t_A \cdot p)$ ，這裡是 $m \times n$ 乘 $n \times p$ ， $r$ 是 A 裡面不是空的列數。取首節點指標要 $O(n + p)$ ，暫存陣列清零要 $O(p)$ ，空列會直接跳過。

**轉置：** $O(d + t)$ ，照著每一行往下走，順序剛好就是轉置後的列順序。

### 跟第 6 題的表示法比較：

第 6 題的做法沒有替每一列、每一行開首節點。這部分我沒有實作，只是用分析的，而且假設建行串列時有用陣列記住尾巴。

**輸入、複製、指定：** 第 6 題大約是 $O(n + t)$ ，少了首節點的成本。

**輸出：** 第 6 題是 $O(t)$ ，不用管空列。

**解構子：** 第 6 題可以做到 $O(1)$ ，整個環一次接回去。

**加法、減法：** 第 6 題是 $O(n + t_A + t_B)$ 。

**乘法：** 第 6 題是 $O(p + r_A \cdot t_B + c_B \cdot t_A)$ ， $r_A$ 是 A 非空的列數， $c_B$ 是 B 非空的行數。

**轉置：** 第 6 題是 $O(m + t)$ 。

簡單講，矩陣超級稀疏的時候第 6 題的做法比較省，但我這個做法可以直接找到某一列或某一行，用起來比較方便。

### 空間複雜度：

**Matrix：** $O(d + t)$ ，一個 headnode、 $d$ 個首節點，再加 $t$ 個非零節點。

**運算時的暫存：** Builder 要 $O(d)$ 的尾端陣列，乘法還要累加陣列和首節點指標陣列，大約是 $O(n + p)$ 。

**跟二維陣列比：** 二維陣列一定要 $O(mn)$ ，非零項很少的時候用串列省很多。

**Available List：** 回收的節點先放在 av，不會馬上 delete，程式結束前再用 ReleaseAvailable 一次釋放。

## 測試與驗證

~~~shell
$ g++ main.cpp --std=c++17 -o main.exe
$ .\main.exe
[A]
3 3
0 0 1
0 2 2
1 1 3
2 0 4
[B]
3 3
0 0 5
0 2 -2
1 0 6
2 2 7
[A+B]
3 3
0 0 6
1 0 6
1 1 3
2 0 4
2 2 7
[A-B]
3 3
0 0 -4
0 2 4
1 0 -6
1 1 3
2 0 4
2 2 -7
[A*B]
3 3
0 0 5
0 2 12
1 0 18
2 0 20
2 2 -8
[Transpose(A)]
3 3
0 0 1
0 2 4
1 1 3
2 0 2
[Copy of A]
3 3
0 0 1
0 2 2
1 1 3
2 0 4
[Assigned B]
3 3
0 0 5
0 2 -2
1 0 6
2 2 7
[A+C] dimension mismatch
[Bad input] rejected
~~~

$ 代表使用者在 shell 中的輸入。

g++ main.cpp --std=c++17 -o main.exe 是編譯指令，要在 homework4/src 資料夾裡執行。

.\main.exe 是執行指令。

最後沒有 $ 的部分就是程式實際輸出的結果。輸出的矩陣第一行是列數和行數，後面每行是「列 行 值」。

### 驗證說明

先拿這兩個矩陣來測：

$$
A = \begin{bmatrix} 1 & 0 & 2 \\ 0 & 3 & 0 \\ 4 & 0 & 0 \end{bmatrix},\quad
B = \begin{bmatrix} 5 & 0 & -2 \\ 6 & 0 & 0 \\ 0 & 0 & 7 \end{bmatrix}
$$

**加法：** 右上角是 $2 + (-2) = 0$ ，剛好消掉，輸出裡也真的沒有那一項。

**減法：** 右上角變成 $2 - (-2) = 4$ ，B 其他項的正負號反過來，跟輸出對得上。

**乘法：** 第 0 列是 $1 \times [5, 0, -2] + 2 \times [0, 0, 7] = [5, 0, 12]$ ，跟輸出一樣。

**轉置：** 原本左下角的 4 跑到右上角，沒問題。

其他幾項測下來也都正常：

**複製建構子和指定運算子：** 複製出來的內容跟 A 一樣，指定之後的內容跟 B 一樣。

**維度不符：** 程式裡的 C 是什麼都沒給的 0 x 0 矩陣，拿 A 去加它會丟出例外，有順利接到。

**錯誤輸入：** 故意給超出範圍的行索引，程式有擋下來。

## 申論及開發報告

### 資料結構的選擇

稀疏矩陣大部分都是 0，用二維陣列存很浪費。串列只存有值的地方，而且運算完會有幾項事先不知道，用串列就可以邊算邊加。

每個節點同時掛在列跟行上面，所以加減乘沿著列走，轉置沿著行走就好，不用重新排序。

用環狀串列加首節點的好處是空列跟有東西的列處理方式一樣，走回首節點就代表走完了。回收的時候也很方便，改幾個指標整列就接回 av。

### 遇到的問題與處理方式

1. **輸入到一半出錯：** 我先讀到暫存矩陣，全部成功才換進去，失敗的話原本的矩陣不會被動到。
2. **淺層複製：** 如果沒有自己寫複製建構子和指定運算子，兩個物件會共用節點，最後重複回收，所以兩個都做深層複製。
3. **算出來是 0：** Append 看到 0 會直接跳過，不會多存節點。
4. **題目的寫法：** 題目的 operator= 後面有 const，這樣就不能修改自己了，所以我把它拿掉。
5. **回收和釋放不一樣：** 解構子只是把節點還給 av，ReleaseAvailable 才是真的 delete，所以我等矩陣都解構完才呼叫它。

### 限制

元素用的是 int，數字太大會溢位。乘法每一個非空列都要掃過 p 個位置，矩陣很寬又很稀疏的時候會比較慢。另外題目是讀到檔尾才結束，我多支援了用空白行結束，方便在同一個輸入裡放兩個矩陣。
