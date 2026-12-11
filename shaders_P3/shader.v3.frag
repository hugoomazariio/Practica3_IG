#version 330 core
#define M_PI 3.1415926538

in vec3 pos;
in vec3 color;
in vec3 norm;
in vec2 coordTex;
in vec3 tang;
in vec3 worldPos; //Posición del objeto en el mundo

uniform sampler2D colorTex;
uniform sampler2D emiTex;
uniform sampler2D normalTex;
uniform sampler2D specularTex;
uniform sampler2D auxiliarTex;

uniform uint timer; // Timer para el control del shader
float time = float(timer);

uniform mat4 view; // Matriz de vista para pasar las luces a coordenadas de cámara (para que no se muevan con la cámara)

out vec4 outColor;


// Propiedades del objeto
vec3 Ka; // Componente ambiental
vec3 Kd; // Componente difusa
vec3 Ks; // Componente especular
vec3 Ke; // Componente emisiva

vec3 N; // Normal
float alpha = 80.0; // Exponente de brillo

// Propiedades de la luz
vec3 Ia = vec3(0.15, 0.15, 0.2); // Intensidad de luz ambiental

vec3 lPos = vec3 (0.0, 2.0, 0.0); // Posición de la luz

// Función auxiliar para el cálculo de Phong (luz difusa y especular)
vec3 phong (vec3 L, vec3 lD, vec3 lS);

//Funciones auxiliares para value noise
float hash(vec3 p);
float valueNoise(vec3 p);
float fbm(vec3 p);

// Función de sombreado
vec3 shade();

void main()
{
	// ------- Texturas ------- 
	Ka = texture(auxiliarTex, coordTex).rgb;
	Kd = texture(colorTex, coordTex).rgb;
	Ks = texture(specularTex, coordTex).rgb;
	Ke = texture(emiTex, coordTex).rgb;

	// ------- Normal Mapping ------- 
	 vec3 T = normalize(tang); // Vector tangente
	 N = normalize (norm); // Vector normal
	 T = normalize(T - dot(T, N) * N); // Gram-Schmidt para asegurarnos que T y N son perpendiculares
	 vec3 B = cross(N, T); // Vector bitangente

	 mat3 TBN = mat3(T, B, N);

	 vec3 normTex = texture(normalTex, coordTex).rgb * 2.0 - 1.0; // Pasamos de [0, 1] a [-1, 1]
	 N = normalize (TBN * normTex);

	 // ------- Niebla ------- 
	  float fogHeight = 0.6;
	  float fogThickness = 0.5;
	  float heightFactor = 1.0 - smoothstep (fogHeight - fogThickness, fogHeight, worldPos.y);

	  vec3 wind = vec3(0.3, 0.0, 0.1) * (time/2000);
	  float maxDensity = 0.8;
	  float density = maxDensity * heightFactor * fbm(worldPos * 1.5 + wind);

	  float dist = length(pos);
	  float f = exp(-density * dist);

	  float background = smoothstep(8.0, 14.0, dist);
	  background *= 1.0 - smoothstep(1.0, 4.0, worldPos.y); // Por encima de y = 6 ya no hay niebla de fondo
	  f = min(f, 1.0 - background);

	  vec3 fogColor = vec3(0.06, 0.03, 0.1); 
	  vec3 color = shade(); // Guardamos los cálculos de la iluminación en una variable

	  outColor = vec4(mix(fogColor, color, f), 1.0);
}

// --------------- Iluminación --------------- 
// Función auxiliar que calcula con una luz proveniente de la dirección L con intensidad difusa lD e especular lS y cel-shading
vec3 phong (vec3 L, vec3 lD, vec3 lS) {

	float nStep = 3.0;
	vec3 c = vec3 (0.0f);

	// LUZ DIFUSA
	float dotNL = max (dot(N, L), 0.0); //Nos quedamos con el producto solo si es positivo
	float dCelShading = floor(dotNL * nStep) / nStep;

	vec3 diffuse = lD * Kd * dCelShading;
	c += diffuse;

	// LUZ ESPECULAR
	if (dotNL > 0.0) { // Solo se hará el cálculo especular si la luz llega al fragmento (producto > 0)
		vec3 V = normalize(-pos);
		vec3 R = normalize(reflect(-L, N)); 

		float factor = max(dot(V, R), 0.0); // Ángulo entre V y R
		float sCelShading = step (0.5, factor); // 1 si factor > 0.5; sino 0
		
		vec3 specular = lS * Ks * sCelShading;
		c += specular;
	}

	return c;
}

// Cálculo de color debido a las luces
vec3 shade() {
	vec3 c = vec3(0.0); 

	// LUZ AMBIENTAL (Solo lo calculamos una vez, dado que aplica a toda la escena por igual)
	c += Ia * Ka;

	// LUCES DIRECCIONALES
		// -- Simulación de luz de la luna --
	vec3 direcMoonlight = normalize(vec3 (-0.5, -1.0, -0.3)); //Es la misma para cualquier objeto
	direcMoonlight = (view * vec4(direcMoonlight, 0.0)).xyz; //Lo pasamos a coordenadas de cámara
	c += phong (-direcMoonlight, vec3(0.35, 0.4, 0.6), vec3(0.5, 0.55, 0.7)); // L = -D

		// -- "Rim light" -- 
	vec3 direcRimLight = normalize(vec3 (0.45, -0.2, 1.0)); //La dejamos en coordenadas de cámara para que siempre se sitúe detrás de los objetos
	c += phong (-direcRimLight, vec3(0.2, 0.6, 0.9), vec3(0.3, 0.5, 1.0));


	// LUZ PUNTUAL (luciérnaga)
	float angFirefly = mod(time * 0.001f, 2.0 * M_PI); //Ángulo de movimiento de la luciernaga
	vec3 centre = vec3(-0.4f, 0.0f, -2.0f); //Centro de la órbita
	float radius = 0.5f; //Radio de la óribita de la luciernaga

	float flickVel = time / 5000.0; //Dividimos el tiempo para que el parpadeo no vaya demasiado rápido
	float wave = 0.5 + 0.5 * sin(flickVel * M_PI); // Onda que va de 0 a 1
	float fireflyFlickering = 0.2 + 0.8 * pow(wave, 2.0); //Parpadeo de la luciernaga

	vec3 fireflyColor = vec3(0.2, 0.9, 0.3) * fireflyFlickering;

	//Calculamos la posición de la luz, que tiene que ser el mismo que el de la luciérnaga
	vec3 posLightFirefly = vec3 (centre.x + cos(angFirefly) * radius,
								centre.y + 1.0 + sin(angFirefly * 3.0) * 0.3,
								centre.z + sin(angFirefly) * radius);

	vec3 posLFireflyCam = (view * vec4(posLightFirefly, 1.0)).xyz; //Lo pasamos a coordenadas de cámara
	vec3 LL = (posLFireflyCam - pos); //Vector de luz

	float dL = length(LL); //Distancia entre la luz y el punto (la luciernaga)
	float atenuationL = 1.0 / (1.0 + 0.7 * dL + 1.8 * dL * dL); 

	c += phong (normalize(LL), fireflyColor * atenuationL, fireflyColor * atenuationL);


	// LUZ FOCAL
	vec3 posFocalLight = vec3 (0.0, 2.0, 0.0);
	posFocalLight = (view * vec4(posFocalLight, 1.0)).xyz;

	vec3 direcFocalLight = vec3 (0.0, -1.0, 0.0);
	direcFocalLight = (view * vec4(direcFocalLight, 0.0)).xyz;

	vec3 LF = (posFocalLight - pos); 

	float cosAngle = dot(-(normalize(LF)), direcFocalLight); // Ángulo entre el foco y el fragmento
	float corte = 25; // Ángulo de corte
	float penumbra = 30; // Ángulo de penumbra
	
	float foco = smoothstep(cos(radians(penumbra)), cos(radians(corte)), cosAngle); //Realizamos una interpolación para suavizar la luz

	c += phong(normalize(LF), vec3(0.55, 0.6, 0.1) * foco, vec3(0.75) * foco);

	// COMPONENTE EMISIVA (solo una vez)
	c += Ke;

	c = clamp(c, 0.0, 1.0);

	return c;
}

// --------------- Ruido --------------- 
float hash(vec3 p) {
	p = fract(p * 0.3183099 + 0.1);
	p *= 17.0;
	return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}

float valueNoise(vec3 p) {
	vec3 i = floor(p);
	vec3 f = fract(p);
	f = f * f * (3.0 - 2.0 * f);

	return mix(mix(mix(hash(i + vec3(0,0,0)), hash(i + vec3(1,0,0)), f.x),
	               mix(hash(i + vec3(0,1,0)), hash(i + vec3(1,1,0)), f.x), f.y),
	           mix(mix(hash(i + vec3(0,0,1)), hash(i + vec3(1,0,1)), f.x),
	               mix(hash(i + vec3(0,1,1)), hash(i + vec3(1,1,1)), f.x), f.y), f.z);
}

float fbm (vec3 p) {
	float value = 0.0;
	float amplitude = 0.5;

	for (int i = 0; i < 4; i++) {
		value += amplitude * valueNoise(p);
		p *= 2.0;
		amplitude *= 0.5;
	}

	return value;
}



/////////////////////////////////////////////////////////////////////

/*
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

*/