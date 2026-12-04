#version 330 core

in vec2 vUV;
in vec3 vWorldPos;
in float vScalar;
in mat3 vTBN;

out vec4 fragColor;

// Matériau
uniform vec3 uColor = vec3(0.8);
uniform float uRoughness = 0.6;
uniform float uMetallic = 0.0;
uniform float uOpacity = 1.0;
uniform int uMode = 0;              // 0 = PBR standard, 1 = terrain

uniform sampler2D uAlbedoMap;
uniform sampler2D uNormalMap;
uniform sampler2D uRoughnessMap;
uniform bool uUseAlbedoMap = false;
uniform bool uUseNormalMap = false;
uniform bool uUseRoughnessMap = false;

// Scène
uniform vec3 uCamPos;
uniform vec3 uLightDir = vec3(0., 50., 0.);   // direction VERS le soleil
uniform vec3 uLightColor = vec3(1.0, 0.96, 0.85);
uniform float uLightIntensity = 3.0;
uniform float uAmbient = 0.6;

// Terrain : plage de la valeur par sommet utilisée pour normaliser la hauteur
uniform float uHeightMin = 0.0;
uniform float uHeightMax = 1.0;

const float PI = 3.14159265359;

vec3 terrainColor(float h, float slope) {
    vec3 sand  = vec3(0.76, 0.70, 0.50);
    vec3 grass = vec3(0.28, 0.45, 0.18);
    vec3 rock  = vec3(0.45, 0.42, 0.40);
    vec3 snow  = vec3(0.95);
    vec3 c = mix(rock, sand, smoothstep(-30, -22, h));
    c = mix(c, grass, smoothstep(0, 3, h));
    c = mix(c, rock, smoothstep(6, 8, h));
    //c = mix(c, snow, smoothstep(0.82, 0.90, h));
    //c = mix(c, rock, smoothstep(0.35, 0.60, slope));   // pentes raides = roche
    return c;
}

float distributionGGX(float NdotH, float a) {
    float a2 = a * a;
    float d = NdotH * NdotH * (a2 - 1.0) + 1.0;
    return a2 / (PI * d * d);
}

float geometrySchlick(float NdotX, float k) {
    return NdotX / (NdotX * (1.0 - k) + k);
}

vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

void main() {
    vec3 Ngeo = normalize(vTBN[2]);

    vec3 albedo = uUseAlbedoMap ? texture(uAlbedoMap, vUV).rgb : uColor;
    if (uMode == 1) {
        float h = vWorldPos.y;
        albedo = terrainColor(h, 1.0 - Ngeo.y);
    }
    albedo = pow(albedo, vec3(2.2));                       // sRGB -> linéaire

    float roughness = uUseRoughnessMap ? texture(uRoughnessMap, vUV).r : uRoughness;
    roughness = clamp(roughness, 0.05, 1.0);

    vec3 N = Ngeo;
    if (uUseNormalMap) {
        vec3 tn = texture(uNormalMap, vUV).rgb * 2.0 - 1.0;
        N = normalize(vTBN * tn);
    }

    vec3 V = normalize(uCamPos - vWorldPos);
    vec3 L = normalize(uLightDir);
    vec3 H = normalize(V + L);

    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 1e-4);
    float NdotH = max(dot(N, H), 0.0);
    float HdotV = max(dot(H, V), 0.0);

    float a = roughness * roughness;
    float k = (roughness + 1.0) * (roughness + 1.0) / 8.0;   // k "direct lighting"
    vec3 F0 = mix(vec3(0.04), albedo, uMetallic);

    float D = distributionGGX(NdotH, a);
    float G = geometrySchlick(NdotV, k) * geometrySchlick(NdotL, k);
    vec3  F = fresnelSchlick(HdotV, F0);

    vec3 specular = D * G * F / (4.0 * NdotV * NdotL + 1e-4);
    vec3 kD = (1.0 - F) * (1.0 - uMetallic);

    vec3 direct = (kD * albedo / PI + specular) * uLightColor * uLightIntensity * NdotL;
    vec3 sky = mix(vec3(0.12, 0.11, 0.10), vec3(0.45, 0.60, 0.85), N.y * 0.5 + 0.5);

    vec3 ambient = albedo * uAmbient;
    //vec3 ambient = sky * albedo * uAmbient;

    vec3 color = ambient + direct;
    //color = color / (color + vec3(1.0));                   // Reinhard
    color = clamp(color, 0.0, 1.0);
    color = pow(color, vec3(1.0 / 2.2));                   // linéaire -> sRGB
    fragColor = vec4(color, uOpacity);
    return;
}
