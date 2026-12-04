uniform sampler2D texture;
uniform float time;

void main() {
    // get the original pixel color
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);

    // make the flame brightness flicker
    float flicker = 0.8
        + 0.1 * sin(time * 13.0)
        + 0.1 * sin(time * 21.0);

    // create a moving pattern across the flame
    float wave = 0.5 + 0.5 * sin(
        gl_FragCoord.x * 0.25 +
        gl_FragCoord.y * 0.12 -
        time * 7.0
    );

    // add warm orange colors
    vec3 orange = vec3(1.0, 0.55, 0.15);
    vec3 color = mix(pixel.rgb, orange, 0.15 + 0.3 * wave);

    // apply the flickering brightness
    color *= flicker;

    // keep the original transparency
    gl_FragColor = vec4(color, pixel.a) * gl_Color;
}