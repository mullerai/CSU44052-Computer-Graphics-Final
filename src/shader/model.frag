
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

    // Inverse-square light falloff
    vec3 irradiance = lightIntensity / (r * r);

    vec3 lighting = brdf * cosineRule * irradiance;

    // Reinhard tone mapping
    vec3 mappedColour = lighting / (vec3(1.0) + lighting);

    // Gamma correction
    vec3 finalColour = pow(mappedColour, vec3(gamma)) * shadow;

    //FragColor = vec4(finalColour, 1.0);
    vec3 tint;
if (fragPosLightSpace.w <= 0.0)
    tint = vec3(0.0, 0.0, 1.0);
else if (any(lessThan(shadowUV, vec2(0.0))) ||
         any(greaterThan(shadowUV, vec2(1.0))))
    tint = vec3(1.0, 0.0, 0.0);
else
    tint = vec3(0.0, 1.0, 0.0);

FragColor = vec4(mix(finalColour, tint, 0.3), 1.0);
    FragColor = vec4(finalColour, 1.0);

}
