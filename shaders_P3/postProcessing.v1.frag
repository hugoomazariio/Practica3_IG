#version 330 core


/*
#define MASK_SIZE 9u
// Máscara de convolución, es un filtro.

const float maskFactor = float (1.0/14.0);

// Desplazamientos.
// Me dice hacia donde me esto desplazando.
const vec2 texIdx[MASK_SIZE] = vec2[](
vec2(-1.0,1.0), vec2(0.0,1.0), vec2(1.0,1.0),
vec2(-1.0,0.0), vec2(0.0,0.0), vec2(1.0,0.0),
vec2(-1.0,-1.0), vec2(0.0,-1.0), vec2(1.0,-1.0));

// Este filtro es una especie de aproximación gaussiana.
// Me dice que peso le pongo.
const float mask[MASK_SIZE] = float[](
float (1.0*maskFactor), float (2.0*maskFactor), float (1.0*maskFactor),
float (2.0*maskFactor), float (2.0*maskFactor), float (2.0*maskFactor),
float (1.0*maskFactor), float (2.0*maskFactor), float (1.0*maskFactor)); 
*/


#define MASK_SIZE 25u

const vec2 texIdx[MASK_SIZE] = vec2[](
vec2(-2.0,2.0f), vec2(-1.0,2.0f), vec2(0.0,2.0f), vec2(-1.0,2.0f), vec2(-2.0,2.0),
vec2(-2.0,1.0f), vec2(-1.0,1.0f), vec2(0.0,1.0f), vec2(-1.0,1.0f), vec2(-2.0,1.0),
vec2(-2.0,0.0f), vec2(-1.0,0.0f), vec2(0.0,0.0f), vec2(-1.0,0.0f), vec2(-2.0,0.0),
vec2(-2.0,-1.0f), vec2(-1.0,-1.0f), vec2(0.0,-1.0f), vec2(-1.0,-1.0f), vec2(-2.0,-1.0),
vec2(-2.0,-2.0f), vec2(-1.0,-2.0f), vec2(0.0,-2.0f), vec2(-1.0,-2.0f), vec2(-2.0,-2.0));

const float maskFactor = float (1.0/65.0);

const float mask[MASK_SIZE] = float[](
1.0*maskFactor, 2.0*maskFactor, 3.0*maskFactor,2.0*maskFactor, 1.0*maskFactor,
2.0*maskFactor, 3.0*maskFactor, 4.0*maskFactor,3.0*maskFactor, 2.0*maskFactor,
3.0*maskFactor, 4.0*maskFactor, 5.0*maskFactor,4.0*maskFactor, 3.0*maskFactor,
2.0*maskFactor, 3.0*maskFactor, 4.0*maskFactor,3.0*maskFactor, 2.0*maskFactor,
1.0*maskFactor, 2.0*maskFactor, 3.0*maskFactor,2.0*maskFactor, 1.0*maskFactor);


//Color de salida
out vec4 outColor;

//Variables Variantes
in vec2 texCoord;

//Textura
uniform sampler2D colorTex;
uniform sampler2D vertexTex;


// Crea una distancia focal, la distancia al plano donde se encuentra el cubo (-25)
const float focalDistance = -25.0;
const float maxDistanceFactor = 1.0/5.0; // Factor de corrección arbitrario, está en 0.50 y lo querremos bajar a 0.10, que depende de la escena


void main()
{
	//Sería más rápido utilizar una variable uniform el tamaño de la textura.
	vec2 ts = vec2(1.0) / vec2 (textureSize (colorTex,0)); // 1 partido de la resolución. 
	
	float dof = abs(texture(vertexTex,texCoord).z -focalDistance) // Coordenada z. La compara con la distancia focal, saldrá 0, El depth of field será 0.
	 * maxDistanceFactor;
	 dof = clamp (dof, 0.0, 2.0); // A partir de 1 es el máximo blur (máxima deformación)
	 // Con dof creo un controlador del efecto, limitado a 0 y 1 que además cuadratizo
	 dof *= dof;

	 // Efecto visual muy típico. Es multiplicado por si mismo (como multiplicar al cuadrado), esto maximiza el efecto.
	// Pasar de 0 a 1 es de manera exponencial, hay que ir subiendo el exponente, esto hace que la curva se exagere mucho más. Yo voy a querer que el desenfoque caiga cuadráticamente.

	
	vec4 color = vec4 (0.0);
	for (uint i = 0u; i < MASK_SIZE; i++) // Para todos los elementos de la máscara
	{
		vec2 iidx = texCoord + ts * texIdx[i]*dof; // Vamos a ir recorriendo todos, un punto central + el desplazamiento, luego eso lo multiplico por el offset (dirección que me muevo) mas el dof (si pongo un 10 incremento el radio del blur) 
		color += texture(colorTex, iidx,0.0) * mask[i]; // Mezclo la textura con el color de los vecinos
		// En programación paralela muchas veces se tiende a tirar a la basura cosas, antes que usar un if
	}
	outColor = color;
	// outColor = vec4(color.rgb*vec3(pow( abs(texture(vertexTex, texCoord).z/ 25.0),10.0)),1.0);
}
