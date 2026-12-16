#include "Matrix2.h"
#include <algorithm>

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

Matrix2 Matrix2::getInitial(int tr)
{
    switch (tr) {
    case jpegTr_NONE:         return Identity();
    case jpegTr_HFLIP:        return FlipHorizontal();
    case jpegTr_ROT180:       return Rotate180();
    case jpegTr_VFLIP:        return FlipVertical();
    case jpegTr_ROT90:        return RotateClockwise90();
    case jpegTr_ROT270:       return RotateCounterClockwise90();
    case jpegTr_HFLIP_ROT270: return RotateClockwise270hflip();
    case jpegTr_HFLIP_ROT90:  return RotateClockwise90hflip();
    }

    return Identity();
}

int Matrix2::getTransform() const
{
    if (*this == Identity())                 return  jpegTr_NONE;         
    if (*this == FlipHorizontal())           return  jpegTr_HFLIP;        
    if (*this == Rotate180())                return  jpegTr_ROT180;       
    if (*this == FlipVertical())             return  jpegTr_VFLIP;        
    if (*this == RotateClockwise90())        return  jpegTr_ROT90;        
    if (*this == RotateCounterClockwise90()) return  jpegTr_ROT270;       
    if (*this == RotateClockwise270hflip())  return  jpegTr_HFLIP_ROT270; 
    if (*this == RotateClockwise90hflip())   return  jpegTr_HFLIP_ROT90;  

    return jpegTr_NONE;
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

Matrix2 Matrix2::RotateClockwise90hflip()
{
    // [0, 1; -1, 0]
    auto m = RotateClockwise90() * FlipHorizontal();
    return m; // Matrix2(0.0f, 1.0f, -1.0f, 0.0f);
}

Matrix2 Matrix2::RotateClockwise270hflip()
{
    // [0, 1; -1, 0]
    auto m = RotateCounterClockwise90() * FlipHorizontal();
    return m; // Matrix2(0.0f, 1.0f, -1.0f, 0.0f);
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

bool areEqual(const float a[4], const float b[4]) {
    return std::equal(a, a + 4, b);
}

bool Matrix2::operator==(const Matrix2& other) const
{
    if (areEqual(this->m, other.m))
        return true;
    return false;
}

float Matrix2::Get(int row, int col) const
{
    return m[row * 2 + col];
}

void Matrix2::Set(int row, int col, float value)
{
    m[row * 2 + col] = value;
}

bool Matrix2::isDimensionSwitched(int tr)
{
    switch (tr) {
    case jpegTr_NONE:  return false;
    case jpegTr_HFLIP: return false;
    case jpegTr_ROT180: return false;
    case jpegTr_VFLIP: return false;
    case jpegTr_ROT90: return true;
    case jpegTr_ROT270: return true;
    case jpegTr_HFLIP_ROT270: return true;
    case jpegTr_HFLIP_ROT90: return true;
    }
    return false;
}

bool Matrix2::isDimensionSwitched() const
{
    return isDimensionSwitched(getTransform());
}
