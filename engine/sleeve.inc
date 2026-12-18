R"GLSL(
uniform vec4 silkPose[63];
struct Fabric {vec3 position;vec3 normalOut;};
Fabric dress(vec3 cut,vec3 normalIn){
 float t=clamp((-cut.y-.078)*31.25,0.,19.9999);
 int i=int(t)*3;t=fract(t);
 vec4 a=mix(silkPose[i],silkPose[i+3],t);
 vec4 b=mix(silkPose[i+1],silkPose[i+4],t);
 vec4 c=mix(silkPose[i+2],silkPose[i+5],t);
 vec3 position=c.xyz+a.xyz*(cut.x-.0012)+b.xyz*(cut.z-.019);
 vec3 normalOut=normalize(a.xyz)*normalIn.x+normalize(b.xyz)*normalIn.z+vec3(a.w,b.w,c.w)*normalIn.y;
 return Fabric(position,normalOut);
}
)GLSL"
