#version 450

layout(location = 0) in vec3 fragPos;
layout(location = 1) in vec3 fragNormal;
layout(location = 2) in vec3 fragColor;

// ---------- UBO (binding 0) ----------
layout(set = 0, binding = 0) uniform UniformBufferObject {
    // Directional
    vec3  lightDir;
    float lightIntensity;
    vec3  lightColor;
    float ambientIntensity;

    vec3  ambientColor;
    float shininess;

    vec3  albedo;
    float _pad0;

    vec3  specularColor;
    float _pad1;

    vec3  viewPos;
    int   pointCount;

    int   spotCount;
    float _pad2;
    float _pad3;
    float _pad4;
} ubo;

// ---------- Point lights SSBO (binding 1) ----------
struct PointLight {
    vec3  position;
    float intensity;
    vec3  color;
    float _pad;
};

layout(std430, set = 0, binding = 1) readonly buffer PointLights {
    PointLight pointLights[];
};

// ---------- Spot lights SSBO (binding 2) ----------
struct SpotLight {
    vec3  position;
    float intensity;
    vec3  color;
    float innerCutoff;   // cos(innerAngle)
    vec3  direction;
    float outerCutoff;   // cos(outerAngle)
};

layout(std430, set = 0, binding = 2) readonly buffer SpotLights {
    SpotLight spotLights[];
};

layout(location = 0) out vec4 outColor;

vec3 calcBlinnPhong(vec3 N, vec3 L, vec3 V, vec3 lightColor, float intensity) {
    vec3 H = normalize(L + V);
    float diff = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), ubo.shininess);

    vec3 diffuse  = diff * lightColor * intensity * ubo.albedo;
    vec3 specular = spec * lightColor * intensity * ubo.specularColor;
    return diffuse + specular;
}

void main() {
    vec3 N = normalize(fragNormal);
    vec3 V = normalize(ubo.viewPos - fragPos);

    // Ambient
    vec3 result = ubo.ambientColor * ubo.ambientIntensity * ubo.albedo;

    // ----- Directional light -----
    vec3 Ldir = normalize(-ubo.lightDir);
    result += calcBlinnPhong(N, Ldir, V, ubo.lightColor, ubo.lightIntensity);

    // ----- Point lights -----
    for (int i = 0; i < ubo.pointCount; ++i) {
        PointLight pl = pointLights[i];
        vec3 L = pl.position - fragPos;
        float dist = length(L);
        L = normalize(L);

        // inverse-square attenuation
        float attenuation = 1.0 / (1.0 + dist * dist);

        result += calcBlinnPhong(N, L, V, pl.color, pl.intensity) * attenuation;
    }

    // ----- Spot lights -----
    for (int i = 0; i < ubo.spotCount; ++i) {
        SpotLight sl = spotLights[i];
        vec3 L = sl.position - fragPos;
        float dist = length(L);
        L = normalize(L);

        // inverse-square attenuation
        float attenuation = 1.0 / (1.0 + dist * dist);

        // soft edges
        float theta = dot(L, normalize(-sl.direction));
        float epsilon = sl.innerCutoff - sl.outerCutoff;
        float intensitySpot = clamp((theta - sl.outerCutoff) / epsilon, 0.0, 1.0);

        result += calcBlinnPhong(N, L, V, sl.color, sl.intensity) * attenuation * intensitySpot;
    }

    outColor = vec4(result, 1.0);
}