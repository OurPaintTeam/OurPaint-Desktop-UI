#version 440
layout(location = 0) in vec2 local;
layout(location = 0) out vec4 result;
layout(std140, binding = 0) uniform Parameters {
    vec4 shape;
    vec4 color;
};
void main() {
    vec2 p = local * shape.xy;
    vec2 extent = shape.xy - vec2(1.0);
    vec2 d = min(p, extent - p);
    float radius = min(shape.z, 0.5 * min(extent.x, extent.y));
    float edge = min(d.x, d.y);
    if (shape.w > 0.5) {
        // A quadratic corner with control point at the outer corner.
        float sum = sqrt(max(d.x, 0.0)) + sqrt(max(p.y, 0.0));
        edge = min(edge, sum * sum - radius);
    } else {
        edge = min(edge, radius - length(max(vec2(radius) - d, vec2(0.0))));
    }
    float coverage = clamp(0.5 + edge / max(0.0001, fwidth(edge)), 0.0, 1.0);
    result = color * coverage;
}
