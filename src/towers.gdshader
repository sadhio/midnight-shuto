shader_type spatial;
varying vec3 world;
void vertex() {
	world = (MODEL_MATRIX * vec4(VERTEX, 1.)).xyz;
}
void fragment() {
	vec2 uv = vec2(world.x + world.z, world.y) / vec2(2.2, 3.3);
	vec2 cell = floor(uv);
	float hash = fract(sin(dot(cell, vec2(12.9898,78.233))) * 43758.5453);
	vec2 edge = abs(fract(uv) - .5);
	float lit = step(.57, hash) * step(edge.x,.35) * step(edge.y,.22);
	ALBEDO = vec3(.039,.05,.078);
	EMISSION = mix(vec3(.28,.57,.86), vec3(1.,.62,.32),step(.86,hash)) * lit * 1.6;
}
