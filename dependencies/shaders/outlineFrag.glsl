#version 330 core

in vec2 TexUV;
flat in int TexLayer;
in vec3 ourColor;
in float FragDistance; // Received from vertex shader

out vec4 FragColor;

uniform sampler2DArray atlas;
uniform vec3 fogColor;
uniform float fogNear;
uniform float fogFar;

void main()
{
    vec4 texColor = texture(atlas, vec3(TexUV, TexLayer));
    vec4 finalColor = texColor * vec4(ourColor, 1.0);

    // Linear fog calculation: 
    // 1.0 = no fog (at fogNear), 0.0 = full fog (at fogFar)
    float fogFactor = (fogFar - FragDistance) / (fogFar - fogNear);
    fogFactor = clamp(fogFactor, 0.0, 1.0);

    // Mix the original color with the fog color based on distance
    FragColor = mix(vec4(fogColor, 1.0), finalColor, fogFactor);
}