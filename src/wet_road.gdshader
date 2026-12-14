shader_type spatial;
uniform sampler2D surface_color : source_color, repeat_enable, filter_linear_mipmap_anisotropic;
uniform sampler2D grain : hint_normal, repeat_enable, filter_linear_mipmap_anisotropic;
uniform sampler2D rough_map : repeat_enable, filter_linear_mipmap_anisotropic;
varying vec2 road;
uniform bool raining = true;
void vertex() {
	road = (MODEL_MATRIX * vec4(VERTEX, 1.)).xz;
}
float noise2(vec2 p) {
	vec2 a = floor(p);
	vec2 t = smoothstep(vec2(0.), vec2(1.), fract(p));
	vec4 h = fract(sin(dot(a,vec2(31.3,75.1)) + vec4(0.,31.3,75.1,106.4))*43758.54);
	return mix(mix(h.x,h.y,t.x),mix(h.z,h.w,t.x),t.y);
}
void fragment() {
	vec2 uv = road * .19;
	float water = smoothstep(.43,.73, noise2(road*.45)*.72 + noise2(road*1.9)*.2 + noise2(road*7.)*.08);
	ALBEDO = texture(surface_color,uv).rgb * vec3(.39,.43,.49) * (1.-water*.42);
	NORMAL_MAP = texture(grain,uv).rgb;
	NORMAL_MAP_DEPTH = mix(.34,.035,water);
	if (raining && water > .15 && !(abs(road.x-80.) < 6.4 && abs(road.y) < 80.)) {
		vec2 tile = road * 2.4;
		float seed = fract(sin(dot(floor(tile),vec2(15.43,47.2))) * 3811.);
		float age = fract(TIME * 1.6 + seed);
		vec2 offset = fract(tile) - .5 + .18 * vec2(seed-.5, fract(seed*31.)-.5);
		float radius = length(offset);
		float wave = (radius - age*.34) * 65.;
		float ripple = sin(wave) * exp(-abs(wave)*.45) * (1.-age);
		NORMAL_MAP.xy += offset / max(.01,radius) * ripple * water * .5;
	}
	ROUGHNESS = mix(.16+.23*texture(rough_map,uv).r,.076,water);
	SPECULAR = .55;
}
