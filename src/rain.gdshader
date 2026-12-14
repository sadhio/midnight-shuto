shader_type spatial;
render_mode unshaded, cull_disabled;
varying vec3 center;
void vertex() {
	center = MODEL_MATRIX[3].xyz;
	VERTEX.x -= VERTEX.y * .11;
	MODELVIEW_MATRIX = VIEW_MATRIX * mat4(INV_VIEW_MATRIX[0], INV_VIEW_MATRIX[1], INV_VIEW_MATRIX[2], MODEL_MATRIX[3]);
}
void fragment() {
	if (abs(center.x-80.) < 6.4 && abs(center.z) < 80. && center.y < 6.9) discard;
	ALBEDO = vec3(.49,.68,.9);
	ALPHA = .34 * smoothstep(0.,.25,min(UV.y,1.-UV.y)) * smoothstep(1.,4.,length(VERTEX));
}
