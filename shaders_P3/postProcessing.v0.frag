#version 330 core

//Color de salida
out vec4 outColor;

//Variables Variantes
in vec2 texCoord;

//Textura
uniform sampler2D colorTex;

void main()
{
	outColor = vec4(textureLod(colorTex, texCoord,0).xyz, 0.6); // Pinta la textura que estoy buscando 
	// Con ese 0.6 puedo hacer un motion blur, si está más bajo está más centrado, si tiene un 1 no se nota.
	// !!!! USO TEXTURELOD EN VEZ DE TEXTURE!!!!

	//outColor = vec4(texCoord,vec2(1.0)); // Verifico que las coords de textura estan bien
}