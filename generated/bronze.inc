R"ART( if(family==13||family==15){
    // Warm stone in the lower hemisphere, dark eaves and a strip of sky.
    // Highlights follow the curved surface even at grazing angles.
    float falloff=1.-clamp(dot(n,-dir),0.,1.);
    float patina=.55*tone(w.zy*15.+w.x*8.)+.45*tone(w.xy*53.+w.z*11.);
    float brushed=tone(w.xy*127.+w.z*61.)-.5;
    float top=smoothstep(-.13,.67,reflected.z);
    float ridge=smoothstep(-.34,-.07,reflected.z)-smoothstep(-.05,.13,reflected.z);
    vec3 bronze=mix(pigment,vec3(.146,.198,.152),smoothstep(.57,.86,patina)*.34);
    float fade=family==15?.42:1.;
    vec3 sheet=normalize(vec3(-.82,.12,.63));
    float soft=pow(max(dot(reflected,sheet),0.),7.);
    float shine=pow(max(dot(reflected,sheet),0.),57.);
    float sparkle=pow(max(dot(reflected,solar.xyz),0.),46.);
    float wash=clamp(.19+n.z*.42+energy*.48,.14,1.);
    col=bronze*(.34+.53*wash+.23*daylight*energy+.105*brushed);
    col+=bronze*(.56*soft+.22*top+.19*ridge);
    vec3 sheen=vec3(1.,.85,.69)*(.105*ridge+.138*max(0.,-reflected.z)+.128*soft);
    sheen+=vec3(.68,.77,.82)*(.13*top+.29*pow(falloff,3.));
    sheen+=vec3(1.,.9,.77)*(.59*shine+.75*daylight*sparkle);
    col+=sheen*fade*(.77+.24*patina);
    if(family==15)col+=vec3(.88,.8,.68)*pow(max(dot(reflected,sheet),0.),125.)*.77;
 }else if(family==14){
    col=pigment*(.53+.374*energy+.105*n.z)+vec3(.075,.054,.031)*tone(uv*62.);
 }
)ART"