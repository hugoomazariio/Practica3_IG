#version 330 core

out vec4 outColor;

in vec3 color;
in vec3 pos;
in vec3 norm;
in vec2 texCoord;

uniform sampler2D colorTex;
uniform sampler2D emiTex;

//recibe las variables del main de posicion/direccion/color e intensidad de las luces
uniform vec3 posFocal; 
uniform float intensityFocal;
uniform vec3 dirDireccional;
uniform float intensityDireccional;
uniform vec3 colorRim;
uniform float intensityRim;

//Propiedades del objeto
vec3 Ka;
vec3 Kd;
vec3 Ks;
vec3 N;
float alpha = 5000.0;
vec3 Ke;

//Propiedades de la luz
vec3 Ia = vec3 (0.3);
vec3 Id = vec3 (1.0);
vec3 Is = vec3 (1.0);
vec3 lpos = vec3 (0.0); 

vec3 shade();

void main()
{
	Ka = texture(colorTex, texCoord).rgb;
	Kd = texture(colorTex, texCoord).rgb;
	Ke = texture(emiTex, texCoord).rgb;
	Ks = vec3 (1.0);

	N = normalize (norm);
	
	outColor = vec4(shade(), 1.0);   
}

vec3 shade()
{
	vec3 c = vec3(0.0);
	c = Ia * Ka;

	vec3 L = normalize (lpos - pos);
	vec3 diffuse = Id * Kd * dot (L,N);
	c += clamp(diffuse, 0.0, 1.0);
	
	vec3 V = normalize (-pos);
	vec3 R = normalize (reflect (-L,N));
	float factor = max (dot (R,V), 0.01);
	vec3 specular = Is*Ks*pow(factor,alpha);
	c += clamp(specular, 0.0, 1.0);

	c+=Ke;
	
	vec3 view = normalize(-pos); //vector que va desde el frag hacia la camara

	if(intensityFocal > 0.0){ //calcula la focal si la intensidad es mayor que 0

	  vec3 posLight = posFocal - pos; //vector desde el fragmento actual hasta la focal
	  float dist = length(posLight); //distancia entre la luz y el fragmento
	  vec3 focalLight = normalize(posLight); //normaliza la direccion hacia la luz
	  float attenuation =  1.0 / (1.0 + 0.1 * dist + 0.02 * dist * dist); //reduce la luz en funcion del aumento de distancia
	
	  float focalDiff = max(dot(N, focalLight), 0.0);//la componente difusa segun el angulo entre la normal y la luz
	  vec3 focalRef = normalize(reflect(-focalLight, N)); //es el vector reflejado de la luz sobre una superficie
	  float focalSpec = pow(max(dot(focalRef, view), 0.01), alpha); //brillo especular

	  c += (Kd * focalDiff + Ks * focalSpec) * intensityFocal * attenuation; //es la suma de la luz focal multiplicada por la intensidad y la atenuacion
	}

	if(intensityDireccional > 0.0){//calcula la luz direccional si la intensidad es mayor que 0
	  vec3 dirLigth = normalize(-dirDireccional); //se normaliza la direccion hacia la fuente de luz
	  float dirDiff = max(dot(N, dirLigth), 0.0); //componente difusa
	  vec3 dirRef = normalize(reflect(-dirLigth, N)); // el vector reflejado
	  float dirSpec = pow(max(dot(dirRef, view), 0.01), alpha); // componente especular

	  c += (Kd * dirDiff + Ks * dirSpec) * intensityDireccional; //la suma de la luz direccional multiplicada por la intensidad
	}

	if(intensityRim > 0.0){
	  float outline = 1.0 - max(dot(N, view), 0.0); //la luz será más fuerte en los bordes de los objetos
	  float rimEffect = pow(clamp(outline, 0.0, 1.0), 3.0); //el brillo

	  c+= colorRim * rimEffect * intensityRim;
	}

	c = clamp (c, 0.0, 1.2);

	return c;
}
