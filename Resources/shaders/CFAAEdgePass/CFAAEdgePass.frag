#version 450

layout (location = 0) out vec3 gCFAAData;

in VERT_OUT {
    vec2 TexCoords;
} VertOut;

uniform sampler2D gNormal;
uniform sampler2D gDepth;

uniform float viewNear = 0.01;
uniform float viewFar = 1000.0;

float LinearizeDepth(float depth) {
    float z = depth * 2.0 - 1.0;
    return (2.0 * viewNear * viewFar) / (viewFar + viewNear - z * (viewFar - viewNear));
}

void main() {
    vec2 texelSize = 1.0 / vec2(textureSize(gNormal, 0));
    vec3 centerNormal = texture(gNormal, VertOut.TexCoords).xyz;
    float centerDepth = LinearizeDepth(texture(gDepth, VertOut.TexCoords).r);

    float maxNormalDiff = 0.0;
    float maxRelDepthDiff = 0.0;

    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            if (x == 0 && y == 0) continue;
            vec2 offsetUV = VertOut.TexCoords + vec2(float(x), float(y)) * texelSize;

            vec3 neighborNormal = texture(gNormal, offsetUV).xyz;
            float variance = 1.0 - max(dot(centerNormal, neighborNormal), 0.0);
            maxNormalDiff = max(maxNormalDiff, variance);

            float neighborDepth = LinearizeDepth(texture(gDepth, offsetUV).r);
            float relDepthDiff = abs(centerDepth - neighborDepth) / max(centerDepth, 0.001);
            maxRelDepthDiff = max(maxRelDepthDiff, relDepthDiff);
        }
    }

    bool isEdge = (maxNormalDiff > 0.01) || (maxRelDepthDiff > 0.02);
    float visibleContrast = clamp(max(maxNormalDiff, maxRelDepthDiff * 10.0), 0.0, 1.0);

    gCFAAData = isEdge ? vec3(1.0, visibleContrast, 0.0) : vec3(0.0, 0.15, 0.0);
}
