#include "BOX.h"
#include "auxiliar.h"


#include <gl/glew.h>
#define SOLVE_FGLUT_WARNING
#include <gl/freeglut.h> 

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>


//////////////////////////////////////////////////////////////
// Datos que se almacenan en la memoria de la CPU
//////////////////////////////////////////////////////////////

//Matrices
glm::mat4	proj = glm::mat4(1.0f);
glm::mat4	view = glm::mat4(1.0f);
glm::mat4	model = glm::mat4(1.0f);


//////////////////////////////////////////////////////////////
// Variables que nos dan acceso a Objetos OpenGL
//////////////////////////////////////////////////////////////
//Por definir

// Shaders
unsigned int vshader; // Identificador del shader de vértices
unsigned int fshader; // Identificador del shader de fragmentos
unsigned int program; // Identificador del programa de shaders

//Variables Uniform
int uModelViewMat;
int uModelViewProjMat;
int uNormalMat;

//Atributos
int inPos;
int inColor;
int inNormal;
int inTexCoord;

//VAO
unsigned int vao; // Objeto contenedor de nuestra geometría

//VBOs que forman parte del objeto
unsigned int posVBO;
unsigned int colorVBO;
unsigned int normalVBO;
unsigned int texCoordVBO;
unsigned int triangleIndexVBO;

//Texturas
unsigned int colorTexId;
unsigned int emiTexId; // Guardo para saber la textura en si

//Texturas Uniform
int uColorTex; // El sampler de la textura
int uEmiTex;

//////////////////////////////////////////////////////////////
// Funciones auxiliares
//////////////////////////////////////////////////////////////
//!!Por implementar

//Declaración de CB
void renderFunc();
void resizeFunc(int width, int height);
void idleFunc();
void keyboardFunc(unsigned char key, int x, int y);
void mouseFunc(int button, int state, int x, int y);

//Funciones de inicialización y destrucción
void initContext(int argc, char** argv);
void initOGL();
void initShader(const char *vname, const char *fname);
void initObj();
void destroy();


//Carga el shader indicado, devuele el ID del shader
//!Por implementar
GLuint loadShader(const char* fileName, GLenum type);

//Crea una textura, la configura, la sube a OpenGL, 
//y devuelve el identificador de la textura 
//!!Por implementar
unsigned int loadTex(const char *fileName);


int main(int argc, char** argv)
{
	std::locale::global(std::locale("spanish"));// acentos ;)

	initContext(argc, argv);
	initOGL();
	initShader("../shaders_P3/shader.v1.vert", "../shaders_P3/shader.v1.frag");
	initObj();
	glutMainLoop(); // Le concedemos a glut el permiso para que esté ejecutándose (es como el bucle principal de juego).
	destroy();

	return 0;
}
	
//////////////////////////////////////////
// Funciones auxiliares 
void initContext(int argc, char** argv){

	// Definimos el contexto con sus parámetros
	glutInit(&argc, argv);
	glutInitContextVersion(3, 3);
	glutInitContextFlags(GLUT_FORWARD_COMPATIBLE);
	glutInitContextProfile(GLUT_CORE_PROFILE);
	//glutInitContextProfile(GLUT_COMPATIBILITY_PROFILE);

	// Creamos la ventana con un doble buffer, color RGBA y profundidad
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH);
	glutInitWindowSize(1024, 1024);
	glutInitWindowPosition(0, 0);
	glutCreateWindow("Prácticas GLSL");

	// Cargamos las extensiones. El Gestor view mira la tarjeta gráfica y mira todas las extensiones disponibles.
	// (Para la memoria, informarnos de que tipo de información podemos sacar y sacarla por consola de comandos.

	glewExperimental = GL_TRUE;
	GLenum err = glewInit();
	if (GLEW_OK != err) 
	{
		std::cout << "Error: " << glewGetErrorString(err) << std::endl;
		exit(-1);
	}
	const GLubyte* oglVersion = glGetString(GL_VERSION);
	std::cout << "This system supports OpenGL Version: " << oglVersion << std::endl; // Esto se puede ampliar y mostrar más información de la que tenemos
	// Con esto ya tendríamos un contexto inicial.

	// Esto se podría hacer en el main directamente, lo hacemos aquí por limpieza
	glutReshapeFunc(resizeFunc);
	glutDisplayFunc(renderFunc);
	glutIdleFunc(idleFunc);
	glutKeyboardFunc(keyboardFunc);
	glutMouseFunc(mouseFunc);

}
void initOGL(){

	glEnable(GL_DEPTH_TEST); // Inicializa el test de profundidad
	glClearColor(0.9f, 0.2f, 0.4f, 0.0f); // Color del fondo

	glFrontFace(GL_CCW); // Las faces son counter-clockwise
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // Aunque me haya equivocado no me doy cuenta, porque pinto las caras traseras
	glEnable(GL_CULL_FACE); // Los poligonos orientados a la cámara se pintan, los que están de espaldas no. (Si no lo hacemos, la GPU hace un trabajo extra y pinta las caras traseras que no se ven)

	// Creamos la matriz de proyección (perspectiva) y la de vista (cámara)
	// Camera
	proj = glm::perspective(glm::radians(60.0f), 1.0f, 0.1f, 50.0f);
	view = glm::mat4(1.0f);
	view[3].z = -6;

}
void destroy(){

	glDetachShader(program, vshader); // Desconecta shaders
	glDetachShader(program, fshader); 
	glDeleteShader(vshader);// Borra los shaders
	glDeleteShader(fshader);
	glDeleteProgram(program); // Borra el programa

	// Ahora nos tenemos que asegurar de que el ArrayBuffer este 0, todos los buffers que hayamos creado los eliminemos y luego eliminamos le de Index
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	if (inPos != -1) glDeleteBuffers(1, &posVBO);
	if (inColor != -1) glDeleteBuffers(1, &colorVBO);
	if (inNormal != -1) glDeleteBuffers(1, &normalVBO);
	if (inTexCoord != -1) glDeleteBuffers(1, &texCoordVBO);
	glDeleteBuffers(1, &triangleIndexVBO);

	glBindVertexArray(0); // Desactivo cualquier tipo de binding
	glDeleteVertexArrays(1, &vao); // Una vez no haya nada activo, borro el VAO
	
	glDeleteTextures(1, &colorTexId);
	glDeleteTextures(1, &emiTexId);
}
void initShader(const char *vname, const char *fname){
	vshader = loadShader(vname, GL_VERTEX_SHADER);
	fshader = loadShader(fname, GL_FRAGMENT_SHADER);

	program = glCreateProgram();
	glAttachShader(program, vshader);
	glAttachShader(program, fshader);

	// Forzamos localizacion de atributos para que coincida con la definición de los shaders
	glBindAttribLocation(program, 0, "inPos");
	glBindAttribLocation(program, 1, "inColor");
	glBindAttribLocation(program, 2, "inNormal");
	glBindAttribLocation(program, 3, "inTexCoord");


	glLinkProgram(program);

	// Comprobamos que se ha enlazado correctamente

	int linked;
	glGetProgramiv(program, GL_LINK_STATUS, &linked);
	if (!linked) // Esto es el código que tenia IGLib del error que nos daba el shader
	{
		//Calculamos una cadena de error
		GLint logLen;
		glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLen);
		char* logString = new char[logLen];
		glGetProgramInfoLog(program, logLen, NULL, logString);
		std::cout << "Error: " << logString << std::endl;
		delete logString;
		glDeleteProgram(program);
		program = 0;
		exit(-1);
	}

	// Le preguntamos donde está cada una de las variables uniformes que hemos definido en el shader. Esto es importante porque si no lo hacemos, no podremos pasarle información al shader.
	uNormalMat = glGetUniformLocation(program, "normal");
	uModelViewMat = glGetUniformLocation(program, "modelView");
	uModelViewProjMat = glGetUniformLocation(program, "modelViewProj");
	
	inPos = glGetAttribLocation(program, "inPos");
	inColor = glGetAttribLocation(program, "inColor");
	inNormal = glGetAttribLocation(program, "inNormal");
	inTexCoord = glGetAttribLocation(program, "inTexCoord"); 
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// En un programa donde haya un -1, es que no lo ha usado.
	// En este caso inTexCoord nos da -1 porque el fragment no lo usa.
	
	// Conseguimos su identificador para pasarselo a los datos
	uColorTex = glGetUniformLocation(program, "colorTex");
	uEmiTex = glGetUniformLocation(program, "emiTex");
}
void initObj(){

	// Creamos un vao y luego lo enlazamos 
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);

	if (inPos != -1) // Si no tengo un identificador con el atributo inPos, no crea el buffer (no se lo pasa).
	{
		glGenBuffers(1, &posVBO); // Crea un buffer
		glBindBuffer(GL_ARRAY_BUFFER, posVBO); // Almacena el buffer
		glBufferData(GL_ARRAY_BUFFER, cubeNVertex * sizeof(float) * 3,
			cubeVertexPos, GL_STATIC_DRAW); // Digo de que tipo es el buffer
		glVertexAttribPointer(inPos, 3, GL_FLOAT, GL_FALSE, 0, 0); // Le estamos diciendo que esta información que pasamos, lo queremos pasar al atributo inPos (en este caso, si ponemos un 0 en vez de inPos funciona). Que es de tipo GL_FLOAT, 
		glEnableVertexAttribArray(inPos);
	}
	if (inColor != -1)
	{
		glGenBuffers(1, &colorVBO);
		glBindBuffer(GL_ARRAY_BUFFER, colorVBO);
		glBufferData(GL_ARRAY_BUFFER, cubeNVertex * sizeof(float) * 3,
			cubeVertexColor, GL_STATIC_DRAW);
		glVertexAttribPointer(inColor, 3, GL_FLOAT, GL_FALSE, 0, 0);
		glEnableVertexAttribArray(inColor);
	}

	if (inNormal != -1)
	{
		glGenBuffers(1, &normalVBO);
		glBindBuffer(GL_ARRAY_BUFFER, normalVBO);
		glBufferData(GL_ARRAY_BUFFER, cubeNVertex * sizeof(float) * 3,
			cubeVertexNormal, GL_STATIC_DRAW);
		glVertexAttribPointer(inNormal, 3, GL_FLOAT, GL_FALSE, 0, 0);
		glEnableVertexAttribArray(inNormal);
	}
	if (inTexCoord != -1)
	{
		glGenBuffers(1, &texCoordVBO);
		glBindBuffer(GL_ARRAY_BUFFER, texCoordVBO);
		glBufferData(GL_ARRAY_BUFFER, cubeNVertex * sizeof(float) * 2,
			cubeVertexTexCoord, GL_STATIC_DRAW);
		glVertexAttribPointer(inTexCoord, 2, GL_FLOAT, GL_FALSE, 0, 0);
		glEnableVertexAttribArray(inTexCoord);
	}

	// Índices del triangulo, las caras
	glGenBuffers(1, &triangleIndexVBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, triangleIndexVBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER,
		cubeNTriangleIndex * sizeof(unsigned int) * 3, cubeTriangleIndex,
		GL_STATIC_DRAW);

	model = glm::mat4(1.0f); // Le metemos una model

	// Cargamos las texturas
	colorTexId = loadTex("../img/color2.png"); // Loadtex pilla el identificador y se lo guarda aquí
	emiTexId = loadTex("../img/emissive.png");
}

GLuint loadShader(const char *fileName, GLenum type){
		unsigned int fileLen;
		char* source = loadStringFromFile(fileName, fileLen);
		//////////////////////////////////////////////
		//Creación y compilación del Shader
		GLuint shader; // Identificador del shader
		shader = glCreateShader(type);
		glShaderSource(shader, 1,
			(const GLchar**)&source, (const GLint*)&fileLen); // Le pasamos el código fuente del shader a la tarjeta gráfica
		glCompileShader(shader); // Le pedimos a la tarjeta grafica que compile un shader
		delete source; // Borra la memoria reservada para recibir el fichero

		//Comprobamos que se compiló bien
		GLint compiled;
		glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
		if (!compiled) // Si no se compiló bien, mostramos el error y salimos del programa
		{
			//Calculamos una cadena de error
			GLint logLen;
			glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);
			char* logString = new char[logLen];
			glGetShaderInfoLog(shader, logLen, NULL, logString);
			std::cout << "Error: " << logString << std::endl;
			delete logString; // Borra la memoria reservada para recibir el error
			glDeleteShader(shader);
			exit(-1);
		}

		return shader; // Devolvemos el identificador del shader. Este return es muy importante porque si no lo hacemos, no podremos usar el shader que hemos compilado.

	}

unsigned int loadTex(const char *fileName){ 
	
	unsigned char* map; // Creo un array para cargar la textura
	unsigned int w, h;
	map = loadTexture(fileName, w, h); // esa textura lo hace loadTexture
	if (!map) // Si lo ha hecho bien recibira algo distinto de 0
	{
		std::cout << "Error cargando el fichero: "
			<< fileName << std::endl;
		exit(-1);
	}
	unsigned int texId;
	glGenTextures(1, &texId);
	glBindTexture(GL_TEXTURE_2D, texId);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA,
		GL_UNSIGNED_BYTE, (GLvoid*)map); // Una vez está activada, los datos están aquí
	// El puntero GLvoid es cualquier cosa

	delete[] map; 

	glGenerateMipmap(GL_TEXTURE_2D); // Creamos el mipmap de la textura
	// La textura que estamos creando le decimos que genere el mipmap, si no se lo decimos OpenGL no lo hace por defecto.
	
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
		GL_LINEAR_MIPMAP_LINEAR);
	// Si este mipmap se lo quitase me da más detalle PERO si pongo la pantalla pequeña me genera ruido(parpadea).
	// Cuando la textura tenga mucha información pero tenga pocos píxeles le digo que use mipmap, si estoy muy cerca de la pantalla (se vea borrosa) le digo que interpole (min_filter)
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP); // El clamp para que no repita la textura
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	
	return texId; // Si no devuelvo el ID no podemos guardarla para después.
}

void renderFunc(){

	// Limpiamos el buffer
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


	// Esto activará el shader
	glUseProgram(program);
	//pintado del objeto!!!!
	
	// Creo mis matrices que están definidas.
	glm::mat4 modelView = view * model;
	glm::mat4 modelViewProj = proj * view * model;
	glm::mat4 normal = glm::transpose(glm::inverse(modelView));
	if (uModelViewMat != -1) // Si está definida usa glUniform.
		glUniformMatrix4fv(uModelViewMat, 1, GL_FALSE,
			&(modelView[0][0]));
	if (uModelViewProjMat != -1)
		glUniformMatrix4fv(uModelViewProjMat, 1, GL_FALSE,
			&(modelViewProj[0][0]));
	if (uNormalMat != -1)
		glUniformMatrix4fv(uNormalMat, 1, GL_FALSE,
			&(normal[0][0])); // Normal 0 0 (el primer elemento de la matriz)

	// Esta matriz normal está hecha por columnas, es amigable para openGL

	//Añadimos las texturas
	if (uColorTex != -1)
	{
		glActiveTexture(GL_TEXTURE0); // Le digo, "Oye, quiero pasar esta textura"
		glBindTexture(GL_TEXTURE_2D, colorTexId); 
		// Tenemos los colores de texturas activas. Una tarjeta gráfica almacena un número determinado de texturas a la vez.
		// Solo usaré dos a la vez.
		glUniform1i(uColorTex, 0); // Esas texturas las conecto con el sampler del shader.
	}
	if (uEmiTex != -1)
	{
		glActiveTexture(GL_TEXTURE0 + 1);
		glBindTexture(GL_TEXTURE_2D, emiTexId);
		glUniform1i(uEmiTex, 1);
	}
	// Le digo que tengo que dibujar, activo el VAO
	glBindVertexArray(vao);
	glDrawElements(GL_TRIANGLES, cubeNTriangleIndex * 3,
		GL_UNSIGNED_INT, (void*)0);
	
	
	glUseProgram(NULL); // A partir de ese momento no hay ningún program Shader activo.
						// A partir de este punto me aseguro de que no pinte nada, no hay ningún shader activo.


	// Mostramos DFB a pantalla.
	glutSwapBuffers();

}
void resizeFunc(int width, int height){

	glViewport(0, 0, width, height);
	glutPostRedisplay(); // Forzamos el dibujado si hay un reescalado

} // Podemos copiar lo que tenemos de la P1

void idleFunc(){
	
	model = glm::mat4(1.0f);
	static float angle = 0.0f;
	angle = (angle > 3.141592f * 2.0f) ? 0 : angle + 0.01f;
	model = glm::rotate(model, angle, glm::vec3(1.0f, 1.0f, 0.0f));

	glutPostRedisplay(); // Cada vez que he tocado, quiero que redibuje (esto hace que el cubo se mueva solo. Si no lo tengo puesto cuando doy click se mueve) 
} // Podemos copiar lo que tenemos de la P1
void keyboardFunc(unsigned char key, int x, int y){} // podemos copiar la gestión de eventos que tenemos en la P1
void mouseFunc(int button, int state, int x, int y) {} // podemos copiar la gestión de eventos que tenemos en la P1









