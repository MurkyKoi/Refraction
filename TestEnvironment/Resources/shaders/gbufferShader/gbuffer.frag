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

uniform sampler2D tDiffuse;
uniform sampler2D tSpecular;

void main() {
	gDiffuse = texture(tDiffuse, VertOut.TexCoords).rgb;
	gNormal = normalize(VertOut.Normal);
	gPosition = VertOut.FragPos;
	gSMR = vec3(texture(tSpecular, VertOut.TexCoords).r, 0.0, 0.0);
}
