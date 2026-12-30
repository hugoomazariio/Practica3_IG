#version 330 core

in vec3 inPos;	


//Variables Variantes
out vec2 texCoord;


void main()
{
	texCoord = inPos.xy*0.5+vec2(0.5); // Le paso en cada uno de los vértices sus coordenadas que van de 0 a 1, lo divido por la mitad y le sumo 0.5 para que vaya de 0 a 1, ya que inPos va de -1 a 1
	gl_Position = vec4 (inPos,1.0); // gl_Position para hacer la proyección!!!!!!!!!!!!!!
	// Este gl position no tiene la transformacion por la modelViewProj, daría un error. Ocupa la pantalla completa, por eso se hace la transformación de -1 a 1 a 0 a 1
}
