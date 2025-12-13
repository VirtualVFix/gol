#version 450

// Input from vertex shader
layout(location = 0) in vec4 frag_color;
layout(location = 1) in vec2 frag_uv;

// Output color
layout(location = 0) out vec4 out_color;

void main() {
    // Simple output (could add effects like rounded corners here)
    out_color = frag_color;
    
    // Optional: Add slight vignette effect to make cells look nicer
    float dist = length(frag_uv - 0.5) * 2.0;
    float vignette = 1.0 - smoothstep(0.8, 1.0, dist);
    out_color.rgb *= mix(0.9, 1.0, vignette);
}

