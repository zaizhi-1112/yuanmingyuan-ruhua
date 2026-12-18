R"BRONZE(
 if(family==16){
    // Baked channels are relief/contact, wear and fur density. Local-space
    // triplanar strokes follow the casting while the reflections move.
    vec3 weight=localN*localN;weight*=weight;
    weight/=max(.0001,dot(weight,vec3(1.)));
    float ao=pigment.r,polish=pigment.g,gloss=smoothstep(.73,.96,polish);
    vec3 m=w-vec3(0.,0.,1.122);
    vec3 grain=texture(grains,m.xy*2.3+m.z*vec2(.97,1.12)).rgb;
    float patches=texture(grains,m.zy*3.8+m.x*vec2(-1.7,2.5)).g;
    float old=smoothstep(.39,.72,grain.g*.69+patches*.31);
    float rubbed=clamp((.14+polish*.72)*(.38+1.17*patches)+smoothstep(.74,.83,grain.g)*.31,0.,1.);
    vec3 copper=mix(vec3(.222,.164,.129),vec3(.122,.114,.109),old);
    copper=mix(copper,vec3(.45,.304,.161),rubbed*.59);
    copper=mix(copper,vec3(.145,.132,.122),gloss*.52);
    copper=mix(copper,vec3(.126,.219,.191),.38*smoothstep(.685,.839,grain.g+.19*(grain.b-.5))*(1.-polish));
    float chisels=0.;
    if(pigment.b>.01){
       float wave=.016*(grain.g-.5)+.002*(grain.b-.5);
       float t=m.z+.36*m.y*m.y-.26*m.x*m.x+wave;
       float side=texture(grains,vec2(m.y*1.23+m.z*.76,t*5.1)).r;
       float face=texture(grains,vec2(m.z*1.4,(m.x*(1.1+m.z*.68)+wave)*5.2)).r;
       float crown=texture(grains,vec2(m.y*1.4,(m.x*(1.2+m.y*.7)+wave)*5.2)).r;
       chisels=(dot(vec3(side,face,crown),weight)-.5)*pigment.b;
    }
    float pores=texture(grains,m.zy*4.6+m.x*vec2(3.81,1.92)).r;
    float chased=texture(grains,m.xz*vec2(4.92,5.44)+vec2(.56,-4.83)*m.y).r;
    float rough=(chisels*.23+.56*(chased-.5)+.52*(pores-.5))*(1.-polish*.93);
    float f=1.-clamp(dot(n,-dir),0.,1.);
    vec3 source=normalize(-rightAx.xyz*.64-forwardAx.xyz*.63+upAx.xyz*.98);
    vec3 softbox=normalize(rightAx.xyz*.91-forwardAx.xyz*.42+upAx.xyz*.59);
    vec3 rim=normalize(rightAx.xyz*.59+forwardAx.xyz*.54+upAx.xyz*.42);
    float k=max(dot(n,source),0.);
    vec3 light1=vec3(1.,.877,.74),light2=vec3(.81,.91,1.);
    float key=max(dot(reflected,source),0.),fill=max(dot(reflected,softbox),0.);
    float bright=pow(key,mix(16.,67.,polish))+pow(fill,mix(20.,70.,polish))*.73;
    float spec=pow(key,100.)+.81*pow(fill,148.);
    if(gloss>.02){
       vec3 q=reflected-source;
       float window1=1.-smoothstep(.065,.119,max(abs(dot(q,rightAx.xyz))*.79,abs(dot(q,upAx.xyz))*1.09));
       q=reflected-softbox;
       float window2=1.-smoothstep(.061,.117,max(abs(dot(q,rightAx.xyz)),abs(dot(q,upAx.xyz))*.78));
       spec+=.79*gloss*(window1+window2);
    }
    vec3 sky=light2*smoothstep(-.06,.64,reflected.z)*.115;
    vec3 foot=light1*smoothstep(.12,.87,-reflected.z)*.102;
    vec3 diffuse=copper*(.36+.08*n.z+.28*energy+.37*k+.08*(patches-.5));
    vec3 ambient=sky+foot+vec3(.25,.205,.154)*pow(f,3.)+light1*pow(max(dot(reflected,rim),0.),11.)*.31;
    vec3 reflectedLight=mix(light2,light1,key*key)*bright*(.248+.119*polish);
    reflectedLight+=light1*spec*(.115+.48*gloss+.17*polish);
    col=(diffuse+ambient+reflectedLight)*ao*(1.+rough);
 }
)BRONZE"
