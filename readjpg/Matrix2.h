#pragma once

class Matrix2
{
public:
    // Constructor - initialize with identity or values
    Matrix2();
    Matrix2(float m00, float m01, float m10, float m11);

    // Static factory methods for common transformations
    static Matrix2 Identity();
    static Matrix2 RotateClockwise90();  // 90 degrees clockwise
    static Matrix2 Rotate180();          // 180 degrees
    static Matrix2 RotateCounterClockwise90();  // 270 degrees clockwise
    static Matrix2 FlipHorizontal();     // Flip X: [-1, 0; 0, 1]
    static Matrix2 FlipVertical();       // Flip Y: [1, 0; 0, -1]

    // Matrix operations
    Matrix2 operator*(const Matrix2& other) const;  // Matrix multiplication

    // Accessors
    float Get(int row, int col) const;
    void Set(int row, int col, float value);

    // Get raw data pointer for OpenGL
    const float* Data() const { return m; }

private:
    float m[4];  // [m00, m01, m10, m11]
};