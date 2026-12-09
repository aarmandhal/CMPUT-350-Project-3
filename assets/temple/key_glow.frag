uniform sampler2D texture;
uniform float time;

void main() {
    // get the original pixel color
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);

    // make the brightness change over time
    float pulse = 0.5 + 0.5 * sin(time * 4.0);

    // mix the original color with gold
    vec3 gold = vec3(1.0, 0.85, 0.2);
    vec3 color = mix(pixel.rgb, gold, 0.2 + 0.4 * pulse);

    // keep the original transparency
    gl_FragColor = vec4(color, pixel.a) * gl_Color;
}