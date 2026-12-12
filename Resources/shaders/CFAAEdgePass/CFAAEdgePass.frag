#version 450

layout (location = 0) out vec3 gCFAAData;

in VERT_OUT {
    vec2 TexCoords;
} VertOut;

uniform sampler2D gNormal;
uniform sampler2D gDepth;

uniform int CFAAScale = 2;
uniform float viewNear = 0.01;
uniform float viewFar = 1000.0;

float LinearizeDepth(float depth) {
    float z = depth * 2.0 - 1.0;
    return (2.0 * viewNear * viewFar) / (viewFar + viewNear - z * (viewFar - viewNear));
}

void main() {
    vec2 texelSize = 1.0 / vec2(textureSize(gNormal, 0));
    vec3 centerNormal = texture(gNormal, VertOut.TexCoords).xyz;
    bool centerHasGeom = dot(centerNormal, centerNormal) > 0.0001;
    float centerDepth = LinearizeDepth(texture(gDepth, VertOut.TexCoords).r);

    float maxNormalGradient = 0.0;
    float maxDepthSpike = 0.0; // Used instead of a depth gradient as it won't cause regions of a flat face to flag as edges
    bool isSilhouette = false;

    // Scale-dependent radius
    int radius = max(1, CFAAScale / 2);
    for (int x = -radius; x <= radius; x++) {
        for (int y = -radius; y <= radius; y++) {
            if (x == 0 && y == 0) continue;
            vec2 stepUV = vec2(float(x), float(y)) * texelSize;
            vec2 offsetUV = VertOut.TexCoords + stepUV;

            // Test if edge borders with sky
            vec3 neighborNormal = texture(gNormal, offsetUV).xyz;
            bool neighborHasGeom = dot(neighborNormal, neighborNormal) > 0.0001;
            if (!centerHasGeom && !neighborHasGeom) continue;
            if (centerHasGeom != neighborHasGeom) {
                isSilhouette = true;
                continue;
            }

            // Get normal gradient
            vec3 normCenter = normalize(centerNormal);
            float variance = 1.0 - max(dot(normCenter, normalize(neighborNormal)), 0.0);
            maxNormalGradient = max(maxNormalGradient, variance);

            // Get depth spike
            float dPos = LinearizeDepth(texture(gDepth, offsetUV).r);
            float dNeg = LinearizeDepth(texture(gDepth, VertOut.TexCoords - stepUV).r);
            float depthSpike = abs(dPos + dNeg - 2.0 * centerDepth) / max(centerDepth, 0.001);
            maxDepthSpike = max(maxDepthSpike, depthSpike);
        }
    }

    // Combine gradients
    bool isEdge = isSilhouette || (maxNormalGradient > 0.01) || (maxDepthSpike > 0.08);
    float visibleContrast = isSilhouette ? 1.0 : clamp(max(maxNormalGradient, maxDepthSpike * 10.0), 0.0, 1.0);

    // Store edge flag in R component, mesh-sky edge flag in G component
    gCFAAData = isEdge ? vec3(1.0, isSilhouette ? 1.0 : 0.0, 0.0) : vec3(0.0, 0.0, 0.0);
}
