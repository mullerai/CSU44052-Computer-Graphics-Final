#version 330 core

in vec2 uv;
out vec4 FragColor;

uniform sampler2D scene;
uniform sampler2D bloom;
uniform float bloomStrength;
uniform float exposure;
uniform bool toneMap;

void main() {
    vec3 hdr = texture(scene, uv).rgb + texture(bloom, uv).rgb * bloomStrength;
    if(toneMap) {
        hdr = hdr * exposure;
        vec3 mapped = hdr/(vec3(1.0) + hdr);
        FragColor = vec4(pow(mapped, vec3(1.0/2.2)), 1.0);
    } else {
        FragColor = vec4(hdr, 1.0);
    }
}