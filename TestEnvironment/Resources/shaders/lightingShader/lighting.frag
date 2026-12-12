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
uniform sampler2D gCFAAPosition;
uniform sampler2D gCFAASMR;
uniform sampler2D gCFAAData;

uniform Light lights[NR_LIGHTS];
uniform vec3 viewPos;
uniform vec3 ambient;
uniform int dataView;

out vec4 FragColor;

void main() {
	switch (dataView) {
		case 0: default: { // Final
			vec3 Diffuse = vec3(0.0);
			vec3 Normal = vec3(0.0);
			vec3 FragPos = vec3(0.0);
			float Specular = 0.0;
			float coverage = 1.0;

			bool isEdge = usingCFAA && (texture(gCFAAData, VertOut.TexCoords).r > 0.5);

			if (isEdge) {
				// Blend from upscaled CFAA GBuffer
				vec2 cfaaTexelSize = 1.0 / vec2(textureSize(gCFAADiffuse, 0));
				float halfSpan = 0.5 * float(CFAAScale - 1);
				float validSamples = 0.0;
				float totalSamples = float(CFAAScale * CFAAScale);

				for (int x = 0; x < CFAAScale; x++) {
					for (int y = 0; y < CFAAScale; y++) {
						vec2 offset = (vec2(float(x), float(y)) - halfSpan) * cfaaTexelSize;
						vec2 subUV = VertOut.TexCoords + offset;

						vec3 sNormal = texture(gCFAANormal, subUV).rgb;
						if (dot(sNormal, sNormal) > 0.0001) {
							Diffuse += texture(gCFAADiffuse, subUV).rgb;
							Normal += sNormal;
							FragPos += texture(gCFAAPosition, subUV).rgb;
							Specular += texture(gCFAASMR, subUV).r;
							validSamples += 1.0;
						}
					}
				}

				if (validSamples < 0.5) discard;

				Diffuse /= validSamples;
				Normal = normalize(Normal);
				FragPos /= validSamples;
				Specular /= validSamples;
				coverage = validSamples / totalSamples;
			} else {
				// Fetch from native resolution GBuffer
				Normal = texture(gNormal, VertOut.TexCoords).rgb;
				if (dot(Normal, Normal) < 0.0001) discard;
				Normal = normalize(Normal);
				Diffuse = texture(gDiffuse, VertOut.TexCoords).rgb;
				FragPos = texture(gPosition, VertOut.TexCoords).rgb;
				Specular = texture(gSMR, VertOut.TexCoords).r;
			}

			// Calculate lighting
			vec3 lighting = Diffuse * ambient;
			vec3 viewDir = normalize(viewPos - FragPos);

			vec3 lightDir = normalize(vec3(5000.0, 8000.0, 4000.0));
			vec3 lightCol = vec3(1.0, 1.0, 1.0);
			vec3 diffuseVal = max(dot(Normal, lightDir), 0.0) * Diffuse * lightCol;

			vec3 halfwayDir = normalize(lightDir + viewDir);
			float specPower = pow(max(dot(Normal, halfwayDir), 0.0), 16.0);
			vec3 specularVal = lightCol * specPower * Specular;

			lighting += diffuseVal + specularVal;
			FragColor = vec4(lighting, coverage);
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
