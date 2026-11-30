#version 450
// The frame through the display's colour table into the image the window is
// shown (display_table.cpp, Draw): what the compute pass does to the copy in
// place, in the one rendering instance that makes the copy. Each channel of
// the frame's pixel, an eight-bit value, is an entry of the table, a 256x1
// image fetched by its texel; rounded, not truncated, as there. Linear between the frame's pixels where the image
// is another size, as the copy it stands for is.
layout(set = 0, binding = 0) uniform mediump sampler2D frame;
layout(set = 0, binding = 1) uniform mediump sampler2D table;
layout(push_constant) uniform Push
{
    vec2 perPixel;   // one over the image's size
} push;
layout(location = 0) out mediump vec4 colour;

void main()
{
    mediump vec4 c = texture(frame, gl_FragCoord.xy * push.perPixel);
    ivec3 at = ivec3(c.rgb * 255.0 + 0.5);
    colour = vec4(texelFetch(table, ivec2(at.r, 0), 0).r, texelFetch(table, ivec2(at.g, 0), 0).g,
                  texelFetch(table, ivec2(at.b, 0), 0).b, c.a);
}
