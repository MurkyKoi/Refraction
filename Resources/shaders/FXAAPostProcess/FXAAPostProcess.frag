#version 450

out vec4 FragColor;

in VERT_OUT {
    vec2 TexCoords;
} VertOut;

uniform sampler2D tScreen;
uniform sampler2D gCFAAData;
uniform int dataView;

// Convert to human-percieved RGB
float Luma(vec3 rgb) {
    return dot(rgb, vec3(0.299, 0.587, 0.114));
}

void main() {
    vec3 centerColor = texture(tScreen, VertOut.TexCoords).rgb;

    // Don't do anything if not using final view or pixels were already supersampled by CFAA
    if (dataView != 0 || texture(gCFAAData, VertOut.TexCoords).r > 0.5) {
        FragColor = vec4(centerColor, 1.0);
        return;
    }

    vec2 texelSize = 1.0 / vec2(textureSize(tScreen, 0));

    float lumaM  = Luma(centerColor);
    float lumaNW = Luma(texture(tScreen, VertOut.TexCoords + vec2(-1.0,  1.0) * texelSize).rgb);
    float lumaNE = Luma(texture(tScreen, VertOut.TexCoords + vec2( 1.0,  1.0) * texelSize).rgb);
    float lumaSW = Luma(texture(tScreen, VertOut.TexCoords + vec2(-1.0, -1.0) * texelSize).rgb);
    float lumaSE = Luma(texture(tScreen, VertOut.TexCoords + vec2( 1.0, -1.0) * texelSize).rgb);

    float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
    float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));
    float lumaRange = lumaMax - lumaMin;

    if (lumaRange < max(0.0312, lumaMax * 0.125)) {
        FragColor = vec4(centerColor, 1.0);
        return;
    }

    vec2 dir;
    dir.x = -((lumaNW + lumaNE) - (lumaSW + lumaSE));
    dir.y =  ((lumaNW + lumaSW) - (lumaNE + lumaSE));

    float dirReduce = max((lumaNW + lumaNE + lumaSW + lumaSE) * (0.25 * 0.125), 1.0 / 128.0);
    float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);
    dir = clamp(dir * rcpDirMin, vec2(-8.0), vec2(8.0)) * texelSize;

    vec3 rgbA = 0.5 * (texture(tScreen, VertOut.TexCoords + dir * (1.0 / 3.0 - 0.5)).rgb + texture(tScreen, VertOut.TexCoords + dir * (2.0 / 3.0 - 0.5)).rgb);
    vec3 rgbB = rgbA * 0.5 + 0.25 * (texture(tScreen, VertOut.TexCoords + dir * -0.5).rgb + texture(tScreen, VertOut.TexCoords + dir *  0.5).rgb);

    float lumaB = Luma(rgbB);
    FragColor = vec4((lumaB < lumaMin || lumaB > lumaMax) ? rgbA : rgbB, 1.0);
}
