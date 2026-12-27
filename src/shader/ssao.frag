#version 330 core

in vec2 uv;
out float FragColor;
uniform sampler2D depthTex;
uniform sampler2D noiseTex;
uniform vec3 samples[64];
uniform int kernelSize;
uniform mat4 projection;
uniform mat4 invProjection;
uniform vec2 noiseScale;
uniform float radius;
uniform float bias;
uniform float power;

vec3 viewPosAt(vec2 coord)
{
    float d = texture(depthTex, coord).r;
    vec4 ndc = vec4(coord * 2.0 - 1.0, d * 2.0 - 1.0, 1.0);
    vec4 v = invProjection * ndc;
    return v.xyz / v.w;
}

void main()
{
    float depth = texture(depthTex, uv).r;

    vec3 P = viewPosAt(uv);
    vec3 N = normalize(cross(dFdx(P), dFdy(P)));

    if (depth >= 1.0) { FragColor = 1.0; return; }

    vec3 rnd = texture(noiseTex, uv * noiseScale).xyz;
    vec3 T = normalize(rnd - N * dot(rnd, N));
    vec3 B = cross(N, T);
    mat3 TBN = mat3(T, B, N);

    float occlusion = 0.0;
    for (int i = 0; i < kernelSize; ++i)
    {
        vec3 s = samples[(i * 64) / kernelSize];

        vec3 samplePos = P + TBN * s * radius;

        vec4 clip = projection * vec4(samplePos, 1.0);
        vec2 sUV = (clip.xy / clip.w) * 0.5 + 0.5;
        if (sUV.x < 0.0 || sUV.x > 1.0 || sUV.y < 0.0 || sUV.y > 1.0) continue;

        if (texture(depthTex, sUV).r >= 1.0) continue;
        float sceneZ = viewPosAt(sUV).z;

        float occluded = (sceneZ >= samplePos.z + bias) ? 1.0 : 0.0;
        float rangeCheck = smoothstep(0.0, 1.0, radius / abs(P.z - sceneZ));

        occlusion += occluded * rangeCheck;
    }

    float ao = 1.0 - occlusion / float(kernelSize);
    FragColor = pow(ao, power);
}