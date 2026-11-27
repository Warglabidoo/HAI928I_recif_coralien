#version 330 core

layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec2 aUV;
layout(location = 2) in float aScalar;   // hauteur / valeur procédurale par sommet
layout(location = 3) in vec3 aNormal;
layout(location = 4) in vec3 aTangent;

uniform mat4 uMVP;
uniform mat4 uModel;
uniform mat3 uNormalMatrix;

out vec2 vUV;
out vec3 vWorldPos;
out float vScalar;
out mat3 vTBN;

void main() {
    vec3 N = normalize(uNormalMatrix * aNormal);
    vec3 T = normalize(mat3(uModel) * aTangent);
    T = normalize(T - dot(T, N) * N);
    vec3 B = cross(N, T);
    vTBN = mat3(T, B, N);

    vWorldPos = vec3(uModel * vec4(aPosition, 1.0));
    vUV = aUV;
    vScalar = aScalar;
    gl_Position = uMVP * vec4(aPosition, 1.0);
}
