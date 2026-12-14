#version 450

const int NR_LIGHTS = 32;
struct Light {
	vec3 Position;
	vec3 Color;

	float Linear;
	float Quadratic;
	float Radius;
};

in VERT_OUT {
	vec2 TexCoords;
} VertOut;
flat in mat4 invViewProj;

uniform bool usingCFAA;
uniform int CFAAScale;
uniform float viewNear = 0.01;
uniform float viewFar = 1000.0;

// Native resolution GBuffer
uniform sampler2D gDiffuse;
uniform sampler2D gNormal;
uniform sampler2D gPosition;
uniform sampler2D gSMR;
uniform sampler2D gDepth;

// CFAA GBuffer + Edge Mask
uniform sampler2D gCFAADiffuse;
uniform sampler2D gCFAANormal;
uniform sampler2D gCFAASMR;
uniform sampler2D gCFAADepth;
uniform sampler2D gCFAAData;

uniform Light lights[NR_LIGHTS];
uniform vec3 viewPos;
uniform vec3 ambient;
uniform int dataView;

out vec4 FragColor;

vec3 EvaluateBlinnPhong(vec3 diffuse, vec3 normal, vec3 fragPos, float specular) {
	vec3 lighting = diffuse * ambient;
	vec3 viewDir = normalize(viewPos - fragPos);

	vec3 lightDir = normalize(vec3(5000.0, 8000.0, 4000.0));
	vec3 lightCol = vec3(1.0, 1.0, 1.0);
	vec3 diffuseVal = max(dot(normal, lightDir), 0.0) * diffuse * lightCol;

	vec3 halfwayDir = normalize(lightDir + viewDir);
	float specPower = pow(max(dot(normal, halfwayDir), 0.0), 16.0);
	vec3 specularVal = lightCol * specPower * specular;

	return clamp(lighting + diffuseVal + specularVal, 0.0, 1.0);
}

vec3 ReconstructWorldPos(vec2 uv, float depth) {
	vec4 ndc = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
	vec4 worldPos = invViewProj * ndc;
	return worldPos.xyz / worldPos.w;
}

void main() {
	switch (dataView) {
		case 0: default: { // Final
			vec3 nativeNormal = texture(gNormal, VertOut.TexCoords).rgb;
			bool hasGeom = dot(nativeNormal, nativeNormal) > 0.0001;
			vec2 cfaaFlags = texture(gCFAAData, VertOut.TexCoords).rg;
			bool isEdge = usingCFAA && (cfaaFlags.r > 0.5);
			bool isSilhouette = cfaaFlags.g > 0.5;

			if (isEdge) {
				// Blend from upscaled CFAA GBuffer
				vec2 cfaaTexelSize = 1.0 / vec2(textureSize(gCFAADiffuse, 0));
				float halfSpan = 0.5 * float(CFAAScale - 1);
				vec3 accumulatedLighting = vec3(0.0);
				float validSamples = 0.0;
				float totalSamples = float(CFAAScale * CFAAScale);

				for (int x = 0; x < CFAAScale; x++) {
					for (int y = 0; y < CFAAScale; y++) {
						vec2 offset = (vec2(float(x), float(y)) - halfSpan) * cfaaTexelSize;
						vec2 subUV = clamp(VertOut.TexCoords + offset, cfaaTexelSize * 0.5, 1.0 - cfaaTexelSize * 0.5);

						// Accumulate lighting
						vec3 sNormal = texture(gCFAANormal, subUV).rgb;
						if (dot(sNormal, sNormal) > 0.0001) {
							float sDepth = texture(gCFAADepth, subUV).r;
							vec3 sFragPos = ReconstructWorldPos(subUV, sDepth);
							vec3 sDiffuse = texture(gCFAADiffuse, subUV).rgb;
							float sSpecular = texture(gCFAASMR, subUV).r;

							accumulatedLighting += EvaluateBlinnPhong(sDiffuse, normalize(sNormal), sFragPos, sSpecular);
							validSamples += 1.0;
						} else if (hasGeom && !isSilhouette) {
							vec3 nDiffuse = texture(gDiffuse, VertOut.TexCoords).rgb;
							vec3 nFragPos = texture(gPosition, VertOut.TexCoords).rgb;
							float nSpecular = texture(gSMR, VertOut.TexCoords).r;

							accumulatedLighting += EvaluateBlinnPhong(nDiffuse, normalize(nativeNormal), nFragPos, nSpecular);
							validSamples += 1.0;
						}
					}
				}

				if (validSamples < 0.5) discard;

				float coverage = validSamples / totalSamples;
				FragColor = vec4(accumulatedLighting / validSamples, coverage);
			} else {
				// Fetch from native resolution GBuffer
				if (!hasGeom) discard;
				vec3 Diffuse = texture(gDiffuse, VertOut.TexCoords).rgb;
				vec3 FragPos = texture(gPosition, VertOut.TexCoords).rgb;
				float Specular = texture(gSMR, VertOut.TexCoords).r;

				FragColor = vec4(EvaluateBlinnPhong(Diffuse, normalize(nativeNormal), FragPos, Specular), 1.0);
			}
		} break;
		case 1: { // Depth
			float z = texture(gDepth, VertOut.TexCoords).r * 2.0 - 1.0;
			float linearDepth = (2.0 * viewNear * viewFar) / (viewFar + viewNear - z * (viewFar - viewNear));
			FragColor = vec4(vec3(linearDepth / viewFar), 1.0);
		} break;
		case 2: { // Diffuse
			FragColor = vec4(texture(gDiffuse, VertOut.TexCoords).rgb, 1.0);
		} break;
		case 3: { // Specular
			FragColor = vec4(vec3(texture(gSMR, VertOut.TexCoords).r), 1.0);
		} break;
		case 4: { // Normals
			FragColor = vec4(texture(gNormal, VertOut.TexCoords).rgb, 1.0);
		} break;
		case 5: { // CFAA Contrast
			FragColor = vec4(texture(gCFAAData, VertOut.TexCoords).rgb, 1.0);
		} break;
	}
}
