#pragma once

/*
* orientation (from jpeg format)
- 1: Normal / Horizontal layout (0° rotation)
- 2: Mirror horizontal
- 3: Rotate 180°
- 4: Mirror vertical
- 5: Mirror horizontal + Rotate 270° Clockwise
- 6: Rotate 90° Clockwise
- 7: Mirror horizontal + Rotate 90° Clockwise
- 8: Rotate 270° Clockwise (90° Counter-Clockwise*/

enum jpegTransform {
    jpegTr_NONE = 1,
    jpegTr_HFLIP = 2,
    jpegTr_ROT180 = 3,
    jpegTr_VFLIP = 4,
    jpegTr_HFLIP_ROT270 = 5,
    jpegTr_ROT90 = 6,
    jpegTr_HFLIP_ROT90 = 7,
    jpegTr_ROT270 = 8
};

class Matrix2
{
public:
    // Constructor - initialize with identity or values
    Matrix2();
    Matrix2(float m00, float m01, float m10, float m11);

    static Matrix2 getInitial(int);

    int getTransform() const;
    static bool isDimensionSwitched(int tr);
    bool isDimensionSwitched() const;

    // Static factory methods for common transformations
    static Matrix2 Identity();
    static Matrix2 RotateClockwise90();  // 90 degrees clockwise
    static Matrix2 Rotate180();          // 180 degrees
    static Matrix2 RotateCounterClockwise90();  // 270 degrees clockwise
    static Matrix2 FlipHorizontal();     // Flip X: [-1, 0; 0, 1]
    static Matrix2 FlipVertical();       // Flip Y: [1, 0; 0, -1]
    static Matrix2 RotateClockwise90hflip();       // Flip Y: [1, 0; 0, -1]
    static Matrix2 RotateClockwise270hflip();       // Flip Y: [1, 0; 0, -1]

    // Matrix operations
    Matrix2 operator*(const Matrix2& other) const;  // Matrix multiplication
    bool operator==(const Matrix2& other) const;  // Matrix multiplication

    // Accessors
    float Get(int row, int col) const;
    void Set(int row, int col, float value);

    // Get raw data pointer for OpenGL
    const float* Data() const { return m; }

private:
    float m[4];  // [m00, m01, m10, m11]
};