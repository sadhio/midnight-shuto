shader_type canvas_item;
uniform sampler2D frame : hint_screen_texture, filter_linear, repeat_disable;
void fragment() {
	vec2 uv = SCREEN_UV;
	vec2 d = uv - .5;
	float edge = dot(d,d);
	vec2 shift = d * edge * .005;
	vec3 c = texture(frame, uv).rgb;
	c.r = texture(frame, uv+shift).r;
	c.b = texture(frame, uv-shift).b;
	float luma = dot(c, vec3(.299,.587,.114));
	c = mix(vec3(luma), c, .76);
	c = max(vec3(0.), (c - .065) * vec3(1.09,1.14,1.01) + vec3(.037,.046,.041));
	c *= 1.0 - .65 * smoothstep(.05,.52,edge);
	float grain = fract(52.982 * fract(dot(floor(FRAGCOORD.xy)+floor(TIME*24.),vec2(.06711,.005837))));
	c += (grain-.5)*.047;
	COLOR = vec4(c,1.);
}
