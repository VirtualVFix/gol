#version 450

// Vertex attributes (from vertex buffer)
layout(location = 0) in vec2 in_position;

// Instance attributes (from instance buffer)
layout(location = 1) in vec2 in_instance_position;
layout(location = 2) in vec4 in_instance_color;
layout(location = 3) in float in_instance_scale;
layout(location = 4) in uint in_instance_state;

// Uniform buffer
layout(binding = 0) uniform UniformBufferObject {
    mat4 view_projection;
} ubo;

// Output to fragment shader
layout(location = 0) out vec4 frag_color;
layout(location = 1) out vec2 frag_uv;

void main() {
    // Calculate world position for this instance
    vec2 scaled_position = in_position * in_instance_scale;
    vec2 world_position = scaled_position + in_instance_position;
    
    // Transform to clip space
    gl_Position = ubo.view_projection * vec4(world_position, 0.0, 1.0);
    
    // Pass color to fragment shader
    frag_color = in_instance_color;
    
    // Pass UV coordinates (for potential effects)
    frag_uv = in_position + 0.5;
}

