#version 330 core

layout(location = 0) in vec3 aPos;

uniform vec2 screenSize;

void main() {
    // Convert from pixel coordinates to NDC
    vec2 pos;
    pos.x = (aPos.x / screenSize.x) * 2.0;
    pos.y = (aPos.y / screenSize.y) * 2.0;
    
    gl_Position = vec4(pos, 0.0, 1.0);
}