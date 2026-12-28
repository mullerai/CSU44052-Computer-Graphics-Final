
#version 330 core

in vec2 TexCoord;
in vec3 FragPosition;
in vec3 Normal;
in vec4 fragPosLightSpace;

out vec4 FragColor;

uniform sampler2D diffuseTexture;
uniform vec3 lightPosition;
uniform vec3 lightIntensity;
uniform sampler2D depthMap;
uniform bool depthPass;

void main()
{

    if (depthPass) {
        return;
    }
    // Sample the model texture
    vec3 color = texture(diffuseTexture, TexCoord).rgb;

    vec3 projectedCoordinates = fragPosLightSpace.xyz / fragPosLightSpace.w;
	projectedCoordinates = projectedCoordinates * 0.5 + 0.5;
    
	
	vec2 shadowUV = projectedCoordinates.xy;
	float depth = projectedCoordinates.z;

    float shadow = 1.0;
	float existingDepth = texture(depthMap, shadowUV).r;
	shadow = (depth >= existingDepth + 1e-3) ? 0.2 : 1.0;

    // Lighting calculations
    float pi = 3.14159;
    float gamma = 1.0 / 2.2;

    float r = length(lightPosition - FragPosition);

    vec3 N = normalize(Normal);
    vec3 L = normalize(lightPosition - FragPosition);

    // Lambertian BRDF
    vec3 brdf = color / pi;

    float cosineRule = max(0.0, dot(N, L));

    vec3 irradiance = lightIntensity / (r * r);
    vec3 lighting = brdf * cosineRule * irradiance * shadow;

    FragColor = vec4(lighting, 1.0);

}
