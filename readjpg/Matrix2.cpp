#include "Matrix2.h"

Matrix2::Matrix2()
{
    // Identity matrix
    m[0] = 1.0f; m[1] = 0.0f;
    m[2] = 0.0f; m[3] = 1.0f;
}

Matrix2::Matrix2(float m00, float m01, float m10, float m11)
{
    m[0] = m00; m[1] = m01;
    m[2] = m10; m[3] = m11;
}

Matrix2 Matrix2::Identity()
{
    return Matrix2(1.0f, 0.0f, 0.0f, 1.0f);
}

Matrix2 Matrix2::RotateClockwise90()
{
    // [0, -1; 1, 0]
    return Matrix2(0.0f, -1.0f, 1.0f, 0.0f);
}

Matrix2 Matrix2::Rotate180()
{
    // [-1, 0; 0, -1]
    return Matrix2(-1.0f, 0.0f, 0.0f, -1.0f);
}

Matrix2 Matrix2::RotateCounterClockwise90()
{
    // [0, 1; -1, 0]
    return Matrix2(0.0f, 1.0f, -1.0f, 0.0f);
}

Matrix2 Matrix2::FlipHorizontal()
{
    // [-1, 0; 0, 1]
    return Matrix2(-1.0f, 0.0f, 0.0f, 1.0f);
}

Matrix2 Matrix2::FlipVertical()
{
    // [1, 0; 0, -1]
    return Matrix2(1.0f, 0.0f, 0.0f, -1.0f);
}

Matrix2 Matrix2::operator*(const Matrix2& other) const
{
    // Matrix multiplication: this * other
    float result00 = m[0] * other.m[0] + m[1] * other.m[2];
    float result01 = m[0] * other.m[1] + m[1] * other.m[3];
    float result10 = m[2] * other.m[0] + m[3] * other.m[2];
    float result11 = m[2] * other.m[1] + m[3] * other.m[3];

    return Matrix2(result00, result01, result10, result11);
}

float Matrix2::Get(int row, int col) const
{
    return m[row * 2 + col];
}

void Matrix2::Set(int row, int col, float value)
{
    m[row * 2 + col] = value;
}