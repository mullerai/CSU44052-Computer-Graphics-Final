#version 330 core

in vec2 uv;
out vec4 FragColor;

uniform sampler2D scene;
uniform float threshold;

void main() {
    vec3 c = texture(scene, uv).rgb;

    float luminance = dot(c, vec3(0.2126, 0.7152, 0.0722));
    float excess = max(luminance - threshold, 0.0);
    FragColor = vec4(c * (excess / max(luminance, 1e-4)), 1.0);
}