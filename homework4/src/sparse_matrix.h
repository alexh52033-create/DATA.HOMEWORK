#ifndef SPARSE_MATRIX_H
#define SPARSE_MATRIX_H

#include <iostream>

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
    friend std::istream &operator>>(std::istream &is, Matrix &m);
    friend std::ostream &operator<<(std::ostream &os, const Matrix &m);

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

#endif
