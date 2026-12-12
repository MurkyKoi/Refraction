#version 450

layout (location = 0) out vec3 gDiffuse;
layout (location = 1) out vec3 gNormal;
layout (location = 2) out vec3 gPosition;
layout (location = 3) out vec3 gSMR;

in VERT_OUT {
    vec4 FragColor;
    vec3 FragPos;
    vec2 TexCoords;
    vec2 ScreenTexCoords;
    vec3 Normal;
} VertOut;

uniform int CFAAScale;
uniform sampler2D tDiffuse;
uniform sampler2D tSpecular;
uniform sampler2D gCFAAEdge;

void main() {
    vec2 texelSize = 1.0 / vec2(textureSize(gCFAAEdge, 0));
    vec2 edgeUV = gl_FragCoord.xy * texelSize;

    // Check subpixel border of edge to minimise seams
    float edge = texture(gCFAAEdge, edgeUV).r;
    edge = max(edge, texture(gCFAAEdge, edgeUV + vec2( texelSize.x, 0.0)).r);
    edge = max(edge, texture(gCFAAEdge, edgeUV + vec2(-texelSize.x, 0.0)).r);
    edge = max(edge, texture(gCFAAEdge, edgeUV + vec2(0.0,  texelSize.y)).r);
    edge = max(edge, texture(gCFAAEdge, edgeUV + vec2(0.0, -texelSize.y)).r);
    if (edge < 0.5) discard;

    gDiffuse = texture(tDiffuse, VertOut.TexCoords).rgb;
    gNormal = normalize(VertOut.Normal);
    gPosition = VertOut.FragPos;
    gSMR = vec3(texture(tSpecular, VertOut.TexCoords).r, 0.0, 0.0);
}
