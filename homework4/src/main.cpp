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

// ---------- Builder ----------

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

// ---------- 基本成員函式 ----------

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

// ---------- 輸入與輸出 ----------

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

// ---------- 運算 ----------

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

// ---------- 測試 ----------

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
