#include <iostream>
#include <sstream>
#include <string>

using namespace std;

struct Triple {
    int row, col, value;
};

struct MatrixNode {
    MatrixNode *down;   // 下面的節點
    MatrixNode *right;   // 右邊的節點
    bool head;   // 是否為首節點
    union {
        MatrixNode *next;
        Triple triple;
    };
};

class Matrix {
    friend istream &operator>>(istream &is, Matrix &m);
    friend ostream &operator<<(ostream &os, const Matrix &m);

public:
    Matrix();   // 空矩陣
    Matrix(const Matrix &a);   // (c)複製
    const Matrix &operator=(const Matrix &a);   // (d)指定
    ~Matrix();   // (e)解構

    Matrix operator+(const Matrix &b) const;   // (f)加
    Matrix operator-(const Matrix &b) const;   // (g)減
    Matrix operator*(const Matrix &b) const;   // (h)乘
    Matrix Transpose() const;   // (i)轉置

    static void ReleaseAvailable();   // 釋放節點

private:
    class Builder;   // 建立矩陣用

    MatrixNode *headnode;   // 矩陣大小
    static MatrixNode *av;   // 回收串列

    static MatrixNode *GetNode();
    MatrixNode **RowHeaders() const;
    void Swap(Matrix &other);
    Matrix Combine(const Matrix &b, int sign) const;
};

MatrixNode *Matrix::av = 0;

// 回收串列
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
            x->next = h;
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
        if (value == 0) return;   // 不存0
        MatrixNode *x = GetNode();
        x->head = false;
        x->triple.row = row;
        x->triple.col = col;
        x->triple.value = value;

        x->right = rowTail[row]->right;   // 接到列尾
        rowTail[row]->right = x;
        rowTail[row] = x;

        x->down = colTail[col]->down;   // 接到行尾
        colTail[col]->down = x;
        colTail[col] = x;

        matrix.headnode->triple.value++;
    }

private:
    Builder(const Builder &);
    Builder &operator=(const Builder &);

    Matrix &matrix;
    MatrixNode **rowTail;
    MatrixNode **colTail;
};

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
        Swap(copy);
    }
    return *this;
}

// 整列接回回收串列
Matrix::~Matrix() {
    MatrixNode *x = headnode->right;
    headnode->right = av;
    av = headnode;
    while (x != headnode) {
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

// 輸入輸出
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

// 讀到檔尾或空行為止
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

    if (is.eof()) is.clear(ios::eofbit);
    m.Swap(result);
    return is;
}

ostream &operator<<(ostream &os, const Matrix &m) {
    int rows = m.headnode->triple.row;
    os << rows << ' ' << m.headnode->triple.col << '\n';
    MatrixNode *h = m.headnode->right;
    for (int i = 0; i < rows; i++, h = h->next)
        for (MatrixNode *p = h->right; p != h; p = p->right)
            os << i << ' ' << p->triple.col << ' ' << p->triple.value << '\n';
    return os;
}

// 加減 sign=1加 -1減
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

// 乘法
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
        if (ha->right == ha) continue;   // 空列跳過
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

// 轉置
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

// 測試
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

    Matrix c;   // 測試大小不符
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

        istringstream bad("2 2\n0 5 1\n");   // 超出範圍
        Matrix m;
        if (!(bad >> m)) cout << "[Bad input] rejected\n";
    }
    Matrix::ReleaseAvailable();
    return 0;
}
