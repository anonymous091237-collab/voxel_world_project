#version 330 core

in vec2 TexUV;
in float LayerIndex;
in float Light;
in float FragDistance;

out vec4 FragColor;

uniform sampler2DArray u_textureArray; 

uniform vec3 fogColor;
uniform float fogNear;
uniform float fogFar;

uniform float blurStart;
uniform float blurEnd;

void main()
{
    // Round LayerIndex to nearest integer for array sampling
    vec4 texColor = texture(u_textureArray, vec3(TexUV, floor(LayerIndex + 0.5)));

    if (texColor.a < 0.1)
        discard;

    vec3 litColor = texColor.rgb * Light;

    float blurFactor = smoothstep(blurStart, blurEnd, FragDistance);

    // Fog Calculation
    float fogFactor = (fogFar - FragDistance) / (fogFar - fogNear);
    fogFactor = clamp(fogFactor, 0.0, 1.0);
    fogFactor = smoothstep(0.0, 1.0, fogFactor);

    vec3 finalColor = mix(fogColor, litColor, fogFactor);
    //finalColor = mix(finalColor, fogColor, blurFactor * 0.3);

    FragColor = vec4(finalColor, texColor.a);
}
