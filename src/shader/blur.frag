#version 330 core

in vec2 uv;
out vec4 FragColor;

uniform sampler2D image;
uniform bool horizontal;

void main() {
    vec2 texel = 1.0 / vec2(textureSize(image, 0));
    const int radius = 6;
    const float sigma = 3.0;

    vec3 sum = vec3(0.0);
    float total = 0.0;

    for (int i = -radius; i <= radius; ++i) {
        float w = exp(-float(i*i) / (2.0*sigma*sigma));
        vec2 offset = horizontal ? vec2(texel.x * float(i), 0.0) : vec2(0.0, texel.y * float(i));
        sum += texture(image, uv + offset).rgb * w;
        total += w;
    }
    FragColor = vec4(sum / total, 1.0);
}