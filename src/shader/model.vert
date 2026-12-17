
#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec3 aNormal;

uniform mat4 MVP;
uniform mat4 modelMatrix;

out vec2 TexCoord;
out vec3 FragPosition;
out vec3 Normal;

void main()
{
    vec4 worldPosition = modelMatrix * vec4(aPosition, 1.0);

    FragPosition = worldPosition.xyz;
    Normal = mat3(transpose(inverse(modelMatrix))) * aNormal;

    TexCoord = aTexCoord;

    gl_Position = MVP * vec4(aPosition, 1.0);
}
