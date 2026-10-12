#version 330 core
layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;
out vec2 TexCoord;
uniform mat2 uTransform;
uniform float uZoom;
void main() {
	gl_Position = vec4(aPos, 0.0, 1.0);
	// Transform coordinates around center (0.5, 0.5)
	vec2 centered = aTexCoord - 0.5;
	// Apply transformation matrix
	vec2 transformed = uTransform * centered;
	// Apply zoom (scale around center)
	// For zoom in: uZoom > 1.0, texture coords get smaller (see more detail)
	// For zoom out: uZoom < 1.0, texture coords get larger (see less detail)

	//transformed = transformed / uZoom;

	// Add back the center offset
	TexCoord = transformed + 0.5;
}
