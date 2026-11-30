#version 330 core

// Input
layout(location = 0) in vec3 vertexPosition;
layout(location = 1) in vec3 vertexNormal;
layout(location = 2) in vec2 vertexUV;
layout(location = 3) in vec4 vertexJoints;
layout(location = 4) in vec4 vertexWeights;

// Output data, to be interpolated for each fragment
out vec3 worldPosition;
out vec3 worldNormal;

uniform mat4 MVP;
uniform mat4 jointMatrices[25];

void main() {
    // Transform vertex
    mat4 skinMatrix = vertexWeights.x * jointMatrices[int(vertexJoints.x)] + vertexWeights.y * jointMatrices[int(vertexJoints.y)] + vertexWeights.z * jointMatrices[int(vertexJoints.z)] + vertexWeights.w * jointMatrices[int(vertexJoints.w)];

    vec4 skinnedPosition = skinMatrix * vec4(vertexPosition, 1.0);
    gl_Position =  MVP * skinnedPosition;

    // World-space geometry 
    worldPosition = skinnedPosition.xyz;
    worldNormal = mat3(skinMatrix) * vertexNormal;
}
