#version 330 core

in vec2 uv;
out vec4 FragColor;

uniform sampler2D scene;
uniform sampler2D bloom;
uniform sampler2D ao;
uniform float bloomStrength;
uniform float aoStrength;
uniform float exposure;
uniform bool toneMap;

void main() {
    float occlusion = mix(1.0, texture(ao, uv).r, aoStrength);

    vec3 hdr = texture(scene, uv).rgb * occlusion + texture(bloom, uv).rgb * bloomStrength;
    if(toneMap) {
        hdr = hdr * exposure;
        vec3 mapped = hdr/(vec3(1.0) + hdr);
        FragColor = vec4(pow(mapped, vec3(1.0/2.2)), 1.0);
    } else {
        FragColor = vec4(hdr, 1.0);
    }
}