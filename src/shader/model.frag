
#version 330 core

in vec2 TexCoord;
in vec3 FragPosition;
in vec3 Normal;

out vec4 FragColor;

uniform sampler2D diffuseTexture;
uniform vec3 lightPosition;
uniform vec3 lightIntensity;

void main()
{
    // Sample the model texture
    vec3 color = texture(diffuseTexture, TexCoord).rgb;

    // Lighting calculations
    float pi = 3.14159;
    float gamma = 1.0 / 2.2;

    float r = length(lightPosition - FragPosition);

    vec3 N = normalize(Normal);
    vec3 L = normalize(lightPosition - FragPosition);

    // Lambertian BRDF
    vec3 brdf = color / pi;

    float cosineRule = max(0.0, dot(N, L));

    // Inverse-square light falloff
    vec3 irradiance = lightIntensity / (r * r);

    vec3 lighting = brdf * cosineRule * irradiance;

    // Reinhard tone mapping
    vec3 mappedColour = lighting / (vec3(1.0) + lighting);

    // Gamma correction
    vec3 finalColour = pow(mappedColour, vec3(gamma));

    FragColor = vec4(finalColour, 1.0);
}
