#version 330 core

layout(location = 0) in vec4 aPos;
layout(location = 1) in vec2 aTexCoord;
layout(location = 2) in float aBlockType; // Added: maps to your blockType float
layout(location = 3) in float aLight;

out vec2 TexUV;
out float LayerIndex; // Added: pass to Fragment Shader
out float Light;
out float FragDistance;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
//uniform vec3 chunkOffset;

void main() {
    vec3 worldPos = aPos.xyz;
    vec4 viewPos  = view * model * vec4(worldPos, 1.0);

    gl_Position = projection * viewPos;

    TexUV        = aTexCoord;
    LayerIndex   = aBlockType; // Send the layer index to the fragment shader
    Light        = aLight;
    FragDistance = length(viewPos.xyz);
}
