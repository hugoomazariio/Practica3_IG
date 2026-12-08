#include "BOX.h"
#include "auxiliar.h"


#include <gl/glew.h>
#define SOLVE_FGLUT_WARNING
#include <gl/freeglut.h> 

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <vector>
#include <random>
#include <cmath>

// Assimp library
#include <assimp/Importer.hpp>  // Para la importación de ficheros
#include <assimp/scene.h> // Estructura de la escena
#include <assimp/postprocess.h> // Flags de procesado

//  ---------------------- DATOS QUE SE ALMACENAN EN LA MEMORIA CPU ----------------------
//Matrices
glm::mat4	proj = glm::mat4(1.0f);
glm::mat4	view = glm::mat4(1.0f);

//  ---------------------- VARIABLES DE ACCESO A OBJETOS OPENGL ----------------------
// VARIABLES GLOBALES DE SHADERS
//Lectura de ficheros
unsigned int vshader;
unsigned int fshader;
unsigned int program;

//Variables Uniform  
int uModelViewMat;
int uModelViewProjMat;
int uNormalMat;

//Atributos 
int inPos;
int inColor;
int inNormal;
int inTexCoord;
int inTangent;

// VARIABLES GLOBALES DE TEXTURAS
// Texturas Uniform 
int uColorTex;
int uEmiTex;
int uNormalTex;
int uSpecularTex;
int uAuxiliarTex;

// VARIABLES PARA EL MOVIMIENTO DE CÁMARA
glm::vec3 cameraPos = glm::vec3(0.0f, 1.0f, 4.0f); // Posición de la cámara en el espacio
glm::vec3 targetPos = glm::vec3(0.0f, 1.0f, -1.0f); // Hacia donde mira la cámara
glm::vec3 upVector = glm::vec3(0.0f, 1.0f, 0.0f); // Vector hacia arriba (eje Y positivo)

float angHor = -90.0f; //Ángulo inicial de la cámara (horizontal). Comenzamos en -90 para que la cámara comience mirando hacia delante
float angVert = 0.0f; //Ángulo inicial de la cámara (vertical)

glm::vec3 frontCam; //Vector que apunta delante de la cámara
glm::vec3 rightCam; //Vector que apunta a la derecha de la cámara
glm::vec3 upCam; //Vector que apunta arriba de la cámara

// Variables para controlar el movimiento del ratón
float lastX = 400.0f;
float lastY = 300.0f;
bool firstMouse = true; // Nos ayuda a reducir saltos incómodos al mover la cámara
bool rightClicPressed; // Detecta si se está pulsando el clic derecho para el movimiento de cámara

// Variables para zoom
float fov = 60.0f; //Ángulo inicial de visión
float aspectRatio = 1; //Proporción de la ventana (ancho-alto)
float nearPlane = 0.1f; // Plano near
float farPlane = 30.0f; // Plano far 

//VARIABLES MANEJO DE LUCES 

bool lightOn = false; //nos indica si estamos modificanco luces (true) o no
char selectLight = ' '; //variable que guarda la luz F(focal), D(direccional), R(rim)

glm::vec3 posFocal = glm::vec3(0.0f, 2.0f, 2.0f); //la posicion inicial de la focal
float intensityFocal = 0.5f; //intensidad inicial de la focal

glm::vec3 dirDireccional = glm::vec3(-0.5f, -1.0f, -0.5f);//donde apunta la luz direccional
float intensityDireccional = 0.4f; //intensidad inicial de la direccional 

glm::vec3 colorRim = glm::vec3(0.2f, 0.7f, 1.0f); //color inicial de rim
float intensityRim = 0.3f; //intensidad inicial de rim
int numColorRim = 0; //variable para ir cambiando los colores de rim

int locPosFocal = -1; //guarda la posicion de la variable posFocal
int locIntensityFocal = -1; 
int locDirDireccional = -1;
int locIntensityDireccional = -1;
int locColorRim = -1;
int locIntensityRim = -1;

// VARIABLES PARA EL MANEJO DE MODELOS
// Idenficadores de los objetos de la escena
int objId = -1;

// Modelos cargados
// -- MALLA
struct Mesh {
	unsigned int vao = 0;
	unsigned int vbos[6] = { 0 }; // pos, color, normal, texCoord, tangent, índices
	unsigned int nIndex = 0; // Número de vértices (índices)
	unsigned int colorTex = 0, emiTex = 0, normalTex = 0, specularTex = 0, auxiliarTex = 0; // Texturas
};

std::vector<Mesh> meshes; // Array de meshes

// -- INSTANCIA
struct Instance {
	glm::vec3 position = glm::vec3(0.0f); // Posición de la luciérnaga en el frame actual
	glm::vec3 scale = glm::vec3(1.0f);
	glm::vec3 rotation = glm::vec3(0.0f);

	glm::vec3 originalPosition = glm::vec3(0.0f); // Punto de anclaje de la órbita (en el caso de la luciérnaga)

	glm::mat4 modelMat = glm::mat4(1.0f); // Matriz de modelo
};

// -- MODELO
// Un modelo cargado puede tener varias mallas (una por material), así que se guardan todas juntas
struct Model {
	std::vector<int> ids; // Todas las mallas de un mismo modelo; apuntan al vector de mallas
	std::vector<Instance> instances; // Copias del modelos (cada una con su matriz model)

	/*
	glm::mat4 editRotation = glm::mat4(1.0f); // Giros del editor sobre los ejes locales
	glm::vec3 originalPosition = glm::vec3(0.0f);
	float originalScale = 1.0f;
	glm::vec3 boundsMin = glm::vec3(FLT_MAX);  // Caja en espacio local
	glm::vec3 boundsMax = glm::vec3(-FLT_MAX);
	bool selectable = true; // La skybox no se debe poder seleccionar
	*/
};

std::vector<Model> models; // Todos los modelos de la escena

int fireflyIndex = -1; // Índice inicial de la luciernaga

// Texturas por defecto, por si el objeto cargado no tiene
const std::string texBlackDefault = "../3D_assets/blackDefault.png";
const std::string texNormalDefault = "../3D_assets/normalDefault.png";


// ---------------------- DECLARACIÓN DE FUNCIONES ----------------------
// Declaración de CB
void renderFunc();
void resizeFunc(int width, int height);
void idleFunc();
void keyboardFunc(unsigned char key, int x, int y);
void mouseFunc(int button, int state, int x, int y);
void mouseMoveFunc(int x, int y);
void mouseWheelFunc(int wheel, int dir, int x, int y);

// Funciones de inicialización y destrucción
void initContext(int argc, char** argv);
void initOGL();
void initShader(const char* vname, const char* fname);
void initObj();
void destroy();

// Carga el shader indicado, devuele el ID del shader
GLuint loadShader(const char* fileName, GLenum type);

//Crea una textura, la configura, la sube a OpenGL, y devuelve el identificador de la textura 
unsigned int loadTex(const char* fileName);

// Funciones de carga de objetos
bool DoTheImportThing(const std::string& pFile, float valorEscalado, glm::vec3 position, glm::vec3 rotacion, const std::string& colorTex, const std::string& emiTex
	, const std::string& normalTex, const std::string& specularTex, const std::string& auxiliarTex);

int createObj(unsigned int nTriangles, unsigned int nVertex,
	const unsigned int* triangleIdx, const float* vertexPos,
	const float* vertexColor = NULL, const float* vertexNormal = NULL,
	const float* vertexTexCoord = NULL, const float* vertexTangent = NULL);

// Funciones de texturas
void addColorTex(int id, const char* file);
void addEmissiveTex(int id, const char* file);
void addNormalTex(int id, const char* file);
void addSpecularTex(int id, const char* file);
void addAuxiliarTex(int id, const char* file);

// Funciones de matrices de modelo
glm::mat4 modelMatrix(const Instance& inst); // Matriz de modelo
void updateModel(Model& m); // Envía la matriz de modelo a todas las mallas del modelo (instancias incluidas)
void updateInstance(Instance& inst); // Recalcula la matriz de una instancia

// Función de instanciación
int createInstance(int modelIndex, glm::vec3 pos);

// Creación de una skybox de cielo
void createSkybox();

//  ---------------------- FUNCIÓN MAIN  ---------------------- 
int main(int argc, char** argv)
{
	std::locale::global(std::locale("spanish")); // acentos ;)

	initContext(argc, argv);
	initOGL();
	initShader("../shaders_P3/shader.v1.vert", "../shaders_P3/shader.v1.frag");
	initObj();

	// Creamos un bucle de espera para que glut pueda manejar la entrada del usuario + idleFunc
	glutMainLoop();

	destroy();

	return 0;
}

//  ----------------------  FUNCIONES AUXILIARES ---------------------- 

// ------- CREACIÓN DE CONTEXTO + CONFIGURACIÓN ------- 
void initContext(int argc, char** argv) {

	// -- INICIALIZACIÓN DE CONTEXTO --
	glutInit(&argc, argv);
	glutInitContextVersion(3, 3);
	glutInitContextFlags(GLUT_FORWARD_COMPATIBLE); // No nos preocupamos por la compativilidad
	glutInitContextProfile(GLUT_CORE_PROFILE);
	//glutInitContextProfile(GLUT_COMPATIBILITY_PROFILE);

	// -- CREACIÓN DE VENTANA --
	glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA | GLUT_DEPTH); // Doble buffer, 4 canales con alpha, Z-buffer
	glutInitWindowSize(500, 500); // Ventana de 500 x 500 píxeles
	glutInitWindowPosition(0, 0); // Posición de la ventana en windows
	glutCreateWindow("Prácticas GLSL"); // Nombre de la ventana

	// -- INICIALIZACIÓN DE EXTENSIONES	--
	glewExperimental = GL_TRUE;
	GLenum err = glewInit();

	if (GLEW_OK != err) // Si hay un error al crear el contexto, lo imprimimos
	{
		std::cout << "Error: " << glewGetErrorString(err) << std::endl;
		exit(-1);
	}

	const GLubyte* oglVersion = glGetString(GL_VERSION);
	std::cout << "This system supports OpenGL Version: " << oglVersion << std::endl; // Para comprobar la info de la tarjeta gráfica

	// -- CONTROL DE EVENTOS (CBs) --
	// Glut se comunica con el sistema operativo para detectar eventos, y decide qué procediminentos llamar
	glutReshapeFunc(resizeFunc);
	glutDisplayFunc(renderFunc);
	glutIdleFunc(idleFunc);
	glutKeyboardFunc(keyboardFunc);
	glutMouseFunc(mouseFunc);
	glutMotionFunc(mouseMoveFunc);
}

// ------- CONFIGURACIÓN DE CAUCE ------- 
void initOGL() {
	// -- Test de profundidad --
	glEnable(GL_DEPTH_TEST); // Inicializa el test de profundidad
	glClearColor(0.3f, 0.1f, 0.4f, 0.0f); // Color del fondo

	// -- Configuración de geometría --
	glFrontFace(GL_CCW); // Los polígonos traseros son counter clock-wise
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // Pintamos las 2 caras (frontales y traseras) 
	glEnable(GL_CULL_FACE); //Backface culling (elimiamos caras traseras)

	// -- Matrices de vista y projección --
	// Matriz de proyección
	proj = glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);

	// Matriz de vista
	frontCam = glm::normalize(targetPos - cameraPos); // Vector desde la posición de la cámara hasta la posición a la que apunta (Eje z)
	rightCam = glm::normalize(glm::cross(frontCam, upVector)); //Vector hacia la derecha (eje X)
	upCam = glm::normalize(glm::cross(rightCam, frontCam)); //Vector hacia arriba (eje Y)

	//Construimos la matriz de vista
	view = glm::lookAt(cameraPos, targetPos, upVector); // GLM recibe la posición de la cámara, del target y del vector UP para calcular automaticamente la matriz de vista
}

// ------- DESTRUCCIÓN DE OBJETOS ------- 
void destroy() {
	// -- Shaders --
	glDetachShader(program, vshader); // De-bindeamos
	glDetachShader(program, fshader);
	glDeleteShader(vshader); // Borramos
	glDeleteShader(fshader);
	glDeleteProgram(program);

	// -- Mallas: VAOs, BVOs y texturas de cada una --
	glBindBuffer(GL_ARRAY_BUFFER, 0); // De-bindeamos
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	// Recorremos todas las mallas para ir eliminándolas
	for (Mesh& mesh : meshes) {
		glDeleteVertexArrays(1, &mesh.vao);
		glDeleteBuffers(6, mesh.vbos); // El array se inicializó a 0. OpenGL ignorará los valores que se hayan quedado por defecto

		unsigned int texs[5] = { mesh.colorTex, mesh.emiTex, mesh.normalTex, mesh.specularTex, mesh.auxiliarTex };
		glDeleteTextures(5, texs);
	}

	// -- Vaciamos los vectores de la CPU --
	meshes.clear();
	models.clear();
}

// ------- INICIALIZACIÓN DE SHADER (tras haberlo podido leer) ------- 
void initShader(const char* vname, const char* fname) {
	// -- Llamamos la lectura de los ficheros de shader --
	vshader = loadShader(vname, GL_VERTEX_SHADER);
	fshader = loadShader(fname, GL_FRAGMENT_SHADER);

	// -- Unimos los ficheros --
	program = glCreateProgram();
	glAttachShader(program, vshader);
	glAttachShader(program, fshader);

	// -- Definimos identificadores de atributos (antes de enlazar el programa) --
	glBindAttribLocation(program, 0, "inPos");
	glBindAttribLocation(program, 1, "inColor");
	glBindAttribLocation(program, 2, "inNormal");
	glBindAttribLocation(program, 3, "inTexCoord");
	glBindAttribLocation(program, 4, "inTangent");

	// -- Enlazar los shaders -- 
	glLinkProgram(program);

	// -- Comprobar que se han unido --
	int linked;
	glGetProgramiv(program, GL_LINK_STATUS, &linked); // Devuelve 0 si hay error

	if (!linked)
	{
		//Calculamos una cadena de error 
		GLint logLen;
		glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLen);

		char* logString = new char[logLen]; // Leemos los datos con nueva memoria
		glGetProgramInfoLog(program, logLen, NULL, logString);
		std::cout << "Error: " << logString << std::endl; // Impresión por consola
		delete logString; // Eliminamos reserva de memoria

		glDeleteProgram(program);
		program = 0;
		exit(-1);
	}
	//Busca en el shader los uniforms y guarda los ID, para modificar las luces
	locPosFocal = glGetUniformLocation(program, "posFocal");
	locIntensityFocal = glGetUniformLocation(program, "intensityFocal");
	locDirDireccional = glGetUniformLocation(program, "dirDireccional");
	locIntensityDireccional = glGetUniformLocation(program, "intensityDireccional");
	locColorRim = glGetUniformLocation(program, "colorRim");
	locIntensityRim = glGetUniformLocation(program, "intensityRim");


	// -- Guardamos los identificadores de las variables --
	// Si no se usan, directamente no se definen (-1)
	uNormalMat = glGetUniformLocation(program, "normal");
	uModelViewMat = glGetUniformLocation(program, "modelView");
	uModelViewProjMat = glGetUniformLocation(program, "modelViewProj");

	inPos = glGetAttribLocation(program, "inPos");
	inColor = glGetAttribLocation(program, "inColor");
	inNormal = glGetAttribLocation(program, "inNormal");
	inTexCoord = glGetAttribLocation(program, "inTexCoord");
	inTangent = glGetAttribLocation(program, "inTangent");

	// -- TEXTURAS --
	// Buscamos donde están la texturas 
	uColorTex = glGetUniformLocation(program, "colorTex");
	uEmiTex = glGetUniformLocation(program, "emiTex");
	uNormalTex = glGetUniformLocation(program, "normalTex");
	uSpecularTex = glGetUniformLocation(program, "specularTex");
	uAuxiliarTex = glGetUniformLocation(program, "auxiliarTex");

}

// ------- CARGA DE OBJETOS ------- 

void initObj() {
	// Moto
	if (!DoTheImportThing("../3D_assets/Bike/Bike.obj", 0.7f, glm::vec3(0.3f, 0.0f, -1.0f), glm::vec3(0.0, -30.0, 0.0f), "../3D_assets/Bike/Bike_Textures/Bike_Atlas_BaseColor.png",
		"../3D_assets/Bike/Bike_Textures/Bike_Atlas_Emissive.png", "../3D_assets/Bike/Bike_Textures/Bike_Atlas_Normal.png",
		"../3D_assets/Bike/Bike_Textures/Bike_Atlas_Specular.png", "../3D_assets/Bike/Bike_Textures/Bike_Atlas_Roughness.png")) exit(-1);
	// Espada
	if (!DoTheImportThing("../3D_assets/Sword/Sword.obj", 1.0f, glm::vec3(0.49f, 0.0f, -0.25f), glm::vec3(-10.0f, 0.0f, 15.0f), "../3D_assets/Sword/Sword_Textures/Espada_Diffuse.jpg",
		"../3D_assets/Sword/Sword_Textures/Espada_Emissive.jpeg", "../3D_assets/Sword/Sword_Textures/Espada_Normal.jpg", "../3D_assets/Sword/Sword_Textures/Espada_Specular.jpg", "../3D_assets/Sword/Sword_Textures/Espada_Roughness.jpg")) exit(-1);
	// Farola
	if (!DoTheImportThing("../3D_assets/Lamp/lamp.obj", 0.37f, glm::vec3(-1.6f, 0.0f, 0.0f), glm::vec3(0.0f, 180.0f, 0.0f), "../3D_assets/Lamp/Lamp_Textures/lamp_diffuse.png",
		"../3D_assets/Lamp/Lamp_Textures/lamp_emissive.png", "../3D_assets/Lamp/Lamp_Textures/lamp_normal.png", "../3D_assets/Lamp/Lamp_Textures/lamp_specular.png", "")) exit(-1);
	// Arbusto
	if (!DoTheImportThing("../3D_assets/Bush/bush.obj", 0.8f, glm::vec3(-0.4f, 0.0f, -2.5f), glm::vec3(0.0f, 0.0f, 0.0f), "../3D_assets/Bush/Bush_Textures/bush_diffuse.png",
		"", "../3D_assets/Bush/Bush_Textures/bush_normal.png", "../3D_assets/Bush/Bush_Textures/bush_specular.png", "")) exit(-1);

	// Luciernagas
	// 1. Carga del modelo base
	if (!DoTheImportThing("../3D_assets/Firefly/Firefly.obj", 0.02f, glm::vec3(-1.0f, -1.0f, 0.0f), glm::vec3(0.0f), "../3D_assets/Firefly/Firefly_Textures/firefly_albedo.png",
		"../3D_assets/Firefly/Firefly_Textures/firefly_emissive.png", "../3D_assets/Firefly/Firefly_Textures/firefly_normal.png",
		"../3D_assets/Firefly/Firefly_Textures/firefly_bump.png", "../3D_assets/Firefly/Firefly_Textures/firefly_opacity.png")) exit(-1);
	fireflyIndex = models.size() - 1; // variable que guarda el índice de luciernaga

	// 2. Creación de instancias de las luciérnagas
	createInstance(fireflyIndex, glm::vec3(1.0f, 0.5f, -2.0f));
	createInstance(fireflyIndex, glm::vec3(-2.0f, 1.0f, -1.0f));
	createInstance(fireflyIndex, glm::vec3(0.5f, 1.5f, 1.0f));

	// Caja de cielo
	createSkybox();

	// DEPURACIÓN: exit(-1) para que se cierre el programa al fallar una carga. Para que sea más limpio podríamos cambiar el initObj para que devuelva un bool, y en el main poner que si !initObj que salga un error en consola y se cierre el programa. 
}

// ------- CONFIGURACIÓN DE SHADERS -------
GLuint loadShader(const char* fileName, GLenum type) {

	// -- Tipo y fichero que va a leer --
	unsigned int fileLen;
	char* source = loadStringFromFile(fileName, fileLen);

	// -- Creación y compilación del Shader --
	GLuint shader; // Idenrtificador del shader
	shader = glCreateShader(type); // Tipo del shaders
	glShaderSource(shader, 1, (const GLchar**)&source, (const GLint*)&fileLen); // Texto que hay que compilar (cast de puntero) 
	glCompileShader(shader); // Compilación del shader en la tarjeta gráfica
	delete source; // Borramos la memoria reservada


	// -- Comprobamos que se compiló bien --
	GLint compiled;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled); // Devuelve 0 si hay un error

	if (!compiled) // Si no se compila
	{
		//Calculamos una cadena de error 
		GLint logLen;
		glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);

		char* logString = new char[logLen]; // Reserva de memoria de los datos del shader
		glGetShaderInfoLog(shader, logLen, NULL, logString);
		std::cout << "Error: " << logString << std::endl; // Salida del error por pantalla
		delete logString; // Eliminación de la reserva de memoria

		glDeleteShader(shader); // Borramos el shader creado
		exit(-1); // Salimos del programa (deberiamos de avisar que no funciona y compilar uno por defecto 
	}

	return shader; // Devolvemos el identificador

}

// ------- TEXTURAS -------
unsigned int loadTex(const char* fileName) {

	unsigned char* map;
	unsigned int w, h;
	map = loadTexture(fileName, w, h); // Cargamos la textura
	if (!map) // Si no se carga devuelve 0
	{
		std::cout << "Error cargando el fichero: "
			<< fileName << std::endl;
		exit(-1);
	}

	// -- Creo y bindeo la textura --
	unsigned int texId;
	glGenTextures(1, &texId);
	glBindTexture(GL_TEXTURE_2D, texId);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, (GLvoid*)map);

	delete[] map; // Borramos el puntero

	// -- Generar mipmaps de texturas -- 
	glGenerateMipmap(GL_TEXTURE_2D);

	// Configurar modo de acceso
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);

	//Filtro anisotrópico

	if (GLEW_EXT_texture_filter_anisotropic) { //se comprueba si la tarjeta gráfica y el contexto soprtan el filtro
		GLfloat fLargest = 1.0f; //variable que guarda el nivel max 
		glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &fLargest); //consulta cual es el valor max que soporta la GPU y se lo pasa a fLargest
		glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, fLargest); //aplica el grado maximo sacado anteriormente
	}

	return texId; // Devolemos el id
}

// ------- DIBUJADO -------
void renderFunc() {
	// Limpiar el buffer antes de pintar
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	// Activamos el shader para que se pinte (usa la lista de shaders definida)
	glUseProgram(program);

	//En el caso de que exista el shader y esté activo se le manda los valores actualizados para poder ser pintados
	if (locPosFocal != -1) glUniform3fv(locPosFocal, 1, &posFocal.x);
	if (locIntensityFocal != -1) glUniform1f(locIntensityFocal, intensityFocal);
	if (locDirDireccional != -1) glUniform3fv(locDirDireccional, 1, &dirDireccional.x);
	if (locIntensityDireccional != -1) glUniform1f(locIntensityDireccional, intensityDireccional);
	if (locColorRim != -1) glUniform3fv(locColorRim, 1, &colorRim.x);
	if (locIntensityRim != -1) glUniform1f(locIntensityRim, intensityRim);

	// ------- RENDERIZADO DE MODELO (de todas las mallas) -------
	for (const Model& model : models) { // Recorremos todas las mallas
		for (int id : model.ids) {
			const Mesh& mesh = meshes[id];

			// -- Activamos VAO y texturas de la malla (una vez para todas las copias) --
			glBindVertexArray(mesh.vao);

			if (uColorTex != -1) // La textura de color se está usando (!= -1)
			{
				glActiveTexture(GL_TEXTURE0); // Identificador de textura activa (distinto de 0)
				glBindTexture(GL_TEXTURE_2D, mesh.colorTex); // Bindear las texturas 
				glUniform1i(uColorTex, 0); // Las unimos con el sampler del shader
			}

			if (uEmiTex != -1) // Ídem
			{
				glActiveTexture(GL_TEXTURE0 + 1);
				glBindTexture(GL_TEXTURE_2D, mesh.emiTex);
				glUniform1i(uEmiTex, 1);
			}

			if (uNormalTex != -1) { // Ídem
				glActiveTexture(GL_TEXTURE0 + 2);
				glBindTexture(GL_TEXTURE_2D, mesh.normalTex);
				glUniform1i(uNormalTex, 2);
			}

			if (uSpecularTex != -1) { // Ídem
				glActiveTexture(GL_TEXTURE0 + 3);
				glBindTexture(GL_TEXTURE_2D, mesh.specularTex);
				glUniform1i(uEmiTex, 3);
			}

			if (uAuxiliarTex != -1) { // Ídem
				glActiveTexture(GL_TEXTURE0 + 4);
				glBindTexture(GL_TEXTURE_2D, mesh.auxiliarTex);
				glUniform1i(uEmiTex, 4);
			}

			// -- Pintamos el mismo VAO con la matriz model de cada copia (una vez por instancia) --
			for (const Instance& inst : model.instances) {
				glm::mat4 modelView = view * inst.modelMat;
				glm::mat4 modelViewProj = proj * view * inst.modelMat;
				glm::mat4 normal = glm::transpose(glm::inverse(modelView));

				if (uModelViewMat != -1) // Comprobamos si están siendo usadas (distinto de -1)
					glUniformMatrix4fv(uModelViewMat, 1, GL_FALSE, &(modelView[0][0])); // Pasamos el dato con el Id y el puntero al dato [0][0]. (Solo pasamos el primer elemento pq el programa sabe que coger después
				if (uModelViewProjMat != -1) // Ídem
					glUniformMatrix4fv(uModelViewProjMat, 1, GL_FALSE, &(modelViewProj[0][0]));
				if (uNormalMat != -1) // Ídem
					glUniformMatrix4fv(uNormalMat, 1, GL_FALSE, &(normal[0][0]));

				glDrawElements(GL_TRIANGLES, mesh.nIndex, GL_UNSIGNED_INT, (void*)0); // Dibujamos la copia

			}
		}
	}

	// A partir de aqui, no hay ningún program shader activo -- pintado del objeto!!!! 
	glUseProgram(NULL);
	// En cada bucle, se activa y desactiva constantemente -- llama al 1, 2, 3... todos los que están cargados en la tarjeta gráfica y se les llama por su Id

	// Mostrar doble FB por pantalla
	glutSwapBuffers();
}

// ------- AJUSTE DEL VIEWPORT -------
void resizeFunc(int width, int height) {
	glViewport(0, 0, width, height);

	//AJUSTAR EL ASPECT RATIO MEDIANTE MATRIZ DE PROYECCIÓN
	if (height == 0)
		height = 1; //Para evitar divisiones entre 0

	aspectRatio = (float)width / (float)height; // Calculamos el aspect ratio
	proj = glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane); // Actualizamos la matriz de proyección
	glutPostRedisplay();
}

// ------- ÁNIMACIÓN -------
void idleFunc() {

	// -- Vuelo de las luciérnagas --
	if (fireflyIndex != -1) {
		float t = glutGet(GLUT_ELAPSED_TIME) * 0.001f; // Segundos desde el inicio

		std::vector<Instance>& copies = models[fireflyIndex].instances; // Nos guardamos localmente el array de instancias de la luciérnaga
		for (size_t i = 0; i < copies.size(); ++i) {
			Instance& f = copies[i];
			float fase = i * 1.7f; // Desfase para que no vuelen todas igual

			f.position = f.originalPosition + glm::vec3(
				0.3f * sin(t * 0.8f + fase),
				0.2f * sin(t * 1.5f + fase),
				0.3f * cos(t * 0.6f + fase));
			f.rotation.y = glm::degrees(t * 0.8 + fase);

			updateInstance(f);
		}
	}

	// -- Llamamos el evento de renderizado -- 
	glutPostRedisplay();
}

// ------- BCs -------
void keyboardFunc(unsigned char key, int x, int y) {

	//TECLAS PARA MANEJAR LUCES

	if (key == 'L' || key == 'l') { //Tecla que nos permite modificar las luces 
		lightOn = !lightOn; //si estaba en true pasa a false y viceversa
		if (lightOn) { //si la variable estaba en true
			std::cout << "Se ha activado la modificacion de luces. Pulsa F (focal), D (direccional), R (rim)" << std::endl;
		}
		else {
			std::cout << "Se ha desactivado la modificación de luces" << std::endl;
		}
		return;
	}

	if (lightOn) {//si lightOn está en true nos permite modificar luces
		//seleccion de luz focal
		if (key == 'F' || key == 'f') {
			selectLight = 'F'; 
			std::cout << "Luz Focal seleccionada. Para subir o bajar la intensidad pulsa + o -. Pulsa H o J para mover la luz en +-X, pulsa K o L para moverla en +-Y y pulsa U o I para moverla en +-Z " << std::endl;
			return; 
		}
		//seleccion de luz direccional
		if (key == 'D' || key == 'd') {
			selectLight = 'D';
			std::cout << "Luz Direccional seleccionada. Para subir o bajar la intensidad pulsa + o -. Pulsa H o J para mover la luz en +-X, pulsa K o L para moverla en +-Y y pulsa U o I para moverla en +-Z " << std::endl;
			return;
		}
		//seleccion de luz rim
		if (key == 'R' || key == 'r') {
			selectLight = 'R';
			std::cout << "Luz Rim seleccionada. Para subir o bajar la intensidad pulsa + o -. Pulsa H o J para mover la luz en +-X, pulsa K o L para moverla en +-Y y pulsa U o I para moverla en +-Z" << std::endl;
			return;
		}
		
		if (key == '+') {
			if (selectLight == 'F') intensityFocal += 0.2; //sube 0.2 la intensidad de la Focal 
			if (selectLight == 'D') intensityDireccional += 0.2; //sube 0.2 la intensidad de la direccional
			if (selectLight == 'R') intensityRim += 0.2; //sube 0.2 la intensidad de rim 
			std::cout << "Subiendo la intensidad" << std::endl;
			return;
		}

		if (key == '-') {
			if (selectLight == 'F') intensityFocal -= 0.2; //baja 0.2 la intensidad de la Focal 
			if (selectLight == 'D') intensityDireccional -= 0.2; //baja 0.2 la intensidad de la direccional
			if (selectLight == 'R') intensityRim -= 0.2; //baja 0.2 la intensidad de rim 
			std::cout << "Bajando la intensidad" << std::endl;
			return;
		}
		//Para mover la luz Focal
		if (selectLight == 'F') {
			if (key == 'V' || key == 'v') {
				posFocal.x -= 0.25f;
				std::cout << "Moviendo la luz en direccion -X" << std::endl;

			} else if (key == 'B' || key == 'b') {
				posFocal.x += 0.25f;
				std::cout << "Moviendo la luz en direccion +X" << std::endl;

			} else if (key == 'N' || key == 'n') {
				posFocal.y -= 0.25f;
				std::cout << "Moviendo la luz en direccion -Y" << std::endl;

			} else if (key == 'M' || key == 'm') {
				posFocal.y += 0.25f;
				std::cout << "Moviendo la luz en direccion +Y" << std::endl;

			} else if (key == 'J' || key == 'j') {
				posFocal.z -= 0.25f;
				std::cout << "Moviendo la luz en direccion -Z" << std::endl;

			} else if (key == 'H' || key == 'h') {
				posFocal.z += 0.25f;
				std::cout << "Moviendo la luz en direccion +Z" << std::endl;
			}
			return;
		}
		//Para mover la luz direccional
		if (selectLight == 'D') {
			if (key == 'V' || key == 'v') {
				dirDireccional.x -= 0.25f;
				std::cout << "Moviendo la luz en direccion -X" << std::endl;
			} else if (key == 'B' || key == 'b') {
				dirDireccional.x += 0.25f;
				std::cout << "Moviendo la luz en direccion +X" << std::endl;
			} else if (key == 'N' || key == 'n') {
				dirDireccional.y -= 0.25f;
				std::cout << "Moviendo la luz en direccion -Y" << std::endl;
			} else if (key == 'M' || key == 'm') {
				dirDireccional.y += 0.25f;
				std::cout << "Moviendo la luz en direccion +Y" << std::endl;
			} else if (key == 'J' || key == 'j') {
				dirDireccional.z -= 0.25f;
				std::cout << "Moviendo la luz en direccion -Z" << std::endl;
			} else if (key == 'H' || key == 'h') {
				dirDireccional.z += 0.25f;
				std::cout << "Moviendo la luz en direccion +Z" << std::endl;
			}
			return;
		}

		//Para modificar el color de la luz rim
		if (selectLight == 'R' && (key == 'C' || key == 'c')) {
			numColorRim = (numColorRim + 1) % 4;
			if (numColorRim == 0) colorRim = glm::vec3(0.2f, 0.7f, 1.0f);
			if (numColorRim == 1) colorRim = glm::vec3(1.0f, 0.2f, 0.6f);
			if (numColorRim == 2) colorRim = glm::vec3(1.0f, 0.8f, 0.2f);
			if (numColorRim == 3) colorRim = glm::vec3(0.4f, 1.0f, 0.5f);
			std::cout << "Has cambiado el color de la luz rim" << std::endl;
			return;
		}

		return;//con esto evitamos que con las teclas WASD QE muevan la camara mientras LightOn esté activo
	}

	//MOVIMIENTO DE LA CÁMARA MEDIANTE TECLADO
	float cameraSpeed = 0.5f; // Distancia que sumamos o restamos para mover la cámara
	float rotationSpeed = 5.0f; // Ángulo que sumamos o restamos para girar la cámara

	//WASD para movimiento, Q y E para rotación
	if (key == 'W' || key == 'w') { // Movimiento hacia delante, sumamos a la posición frontal
		cameraPos += cameraSpeed * frontCam;
		targetPos += cameraSpeed * frontCam;
	}

	if (key == 'S' || key == 's') {	// Movimiento hacia atrás, restamos a la posición frontal
		cameraPos -= cameraSpeed * frontCam;
		targetPos -= cameraSpeed * frontCam;
	}

	if (key == 'D' || key == 'd') { // Movimiento hacia la derecha, sumamos a la derecha
		cameraPos += cameraSpeed * rightCam;
		targetPos += cameraSpeed * rightCam;
	}

	if (key == 'A' || key == 'a') { // Movimiento hacia la izquierda, restamos a la derecha
		cameraPos -= cameraSpeed * rightCam;
		targetPos -= cameraSpeed * rightCam;
	}

	if (key == 'Q' || key == 'q') { // Rotación hacia la izquierda, restamos al ángulo
		angHor -= rotationSpeed;
	}

	if (key == 'E' || key == 'e') { // Rotación hacia la derecha, sumamos al ángulo
		angHor += rotationSpeed;
	}

	// Movemos el targetPos para hacer que la cámara gire
	if (key == 'Q' || key == 'q' || key == 'E' || key == 'e') {
		glm::vec3 frontDirection;
		frontDirection.x = cos(glm::radians(angHor)); // El coseno calcula las coordenadas en el eje X
		frontDirection.y = 0.0f;
		frontDirection.z = sin(glm::radians(angHor)); // El seno calcula las coordenadas en el eje Z

		targetPos = cameraPos + glm::normalize(frontDirection);
	}

	// Actualizamos los vectores de la cámara
	frontCam = glm::normalize(targetPos - cameraPos);
	rightCam = glm::normalize(glm::cross(frontCam, upVector));
	upCam = glm::normalize(glm::cross(rightCam, frontCam));

	// Actualizamos la matriz de vista
	view = glm::lookAt(cameraPos, targetPos, upVector);

}

void mouseFunc(int button, int state, int x, int y) {

	if (button == 2) { //Clic derecho: solo está pulsado entre el botón abajo (state 0) y arriba (state 1)
		rightClicPressed = (state == 0);
		firstMouse = true;
	}

	if (state == GLUT_DOWN) {
		if (button == 3)
			mouseWheelFunc(0, 1, x, y); // Rueda hacia abajo

		if (button == 4)
			mouseWheelFunc(0, -1, x, y); // Rueda hacia arriba
	}
}

void mouseMoveFunc(int x, int y) {

	//MOVIMIENTO DE LA CÁMARA CON EL RATÓN
	if (!rightClicPressed) //Si el clic derecho no está pulsado, no se mueve la cámara
		return;

	if (firstMouse) { //Guarda las posiciones actuales del ratón al pulsar el clic derecho, para evitar saltos de posición
		lastX = x;
		lastY = y;
		firstMouse = false;
	}

	//Calculamos cuánto se ha movido el ratón (en píxeles)
	float xOffset = x - lastX;
	float yOffset = lastY - y;

	//Actualizamos las posiciones
	lastX = x;
	lastY = y;

	//Aplicamos sensibilidad
	float sensitivity = 0.1f;
	xOffset *= sensitivity; // Lo multiplicamos al offset para que el movimiento no sea muy brusco
	yOffset *= sensitivity;

	//Añadimos cuánto se ha movido la cámara a los ángulos horizontal y vertical
	angHor += xOffset;
	angVert += yOffset;

	//Limitamos los ángulos para no romperlo (Si el ángulo vertical llega a 90 grados, puede entrar en conflicto con el vector upVector y romper la matriz de vista)
	if (angVert > 89.0f)
		angVert = 89.0f;
	if (angVert < -89.0f)
		angVert = -89.0f;

	//Convertimos los ángulos a coordenadas para saber a dónde estamos mirando tras mover el ratón
	glm::vec3 frontDirection;
	frontDirection.x = cos(glm::radians(angHor)) * cos(glm::radians(angVert)); //Coseno para calcular el eje x (derecha-izquierda) y coseno para el eje y (la proyección del ángulo vertical en el eje horizontal)
	frontDirection.y = sin(glm::radians(angVert)); //La altura depende solo del ángulo vertical (con el seno)
	frontDirection.z = sin(glm::radians(angHor)) * cos(glm::radians(angVert)); //Seno para calcular el eje z (hacia delante- hacia atrás) y coseno para el eje y (arriba-abajo)

	//Al calcular dónde estamos mirando tras el movimiento, se lo sumamos a la posición actual para girar la cámara con el targetPos
	targetPos = cameraPos + glm::normalize(frontDirection);

	//Actualizamos los vectores de la cámara
	frontCam = glm::normalize(targetPos - cameraPos);
	rightCam = glm::normalize(glm::cross(frontCam, upVector));
	upCam = glm::normalize(glm::cross(rightCam, frontCam));

	view = glm::lookAt(cameraPos, targetPos, upVector);
}

void mouseWheelFunc(int wheel, int dir, int x, int y) {

	//ZOOM CON LA RUEDA DEL RATÓN
	float zoomSpeed = 3.0f; //Ángulo que sumamos al hacer zoom

	if (dir > 0) {
		fov -= zoomSpeed; //Si vamos hacia arriba, el fov se disminuye (más cerca)
	}
	else {
		fov += zoomSpeed; //Si va hacia abajo, el fov aumenta (más lejos)
	}

	// Limitamos el fov
	if (fov < 1.0f)
		fov = 1.0f; // Zoom máximo
	if (fov > 120.0f)
		fov = 120.0f; //Zoom mínimo

	proj = glm::perspective(glm::radians(fov), aspectRatio, nearPlane, farPlane);
}

// ---------------------- CARGA DE OBJETOS ----------------------
bool DoTheImportThing(const std::string& pFile, float scaleValue, glm::vec3 position, glm::vec3 rotation, const std::string& colorTex, const std::string& emiTex
	, const std::string& normalTex, const std::string& specularTex, const std::string& auxiliarTex) {

	// Declaramos sc como variable local
	const aiScene* sc;

	Assimp::Importer importer;
	sc = importer.ReadFile(pFile,
		aiProcess_CalcTangentSpace |
		aiProcess_Triangulate |
		aiProcess_JoinIdenticalVertices |
		aiProcess_SortByPType);

	// Si falla import dime algo
	if (!sc) {
		std::cout << "Falló la carga" << std::endl;
		return false;
	}

	std::cout << "Se han cargado " << sc->mNumMeshes << " mesh(es)" << std::endl;

	// Un modelo puede tener varias mallas (una por material): las agrupamos 
	Model modelo;
	//modelo.boundsMin = glm::vec3(FLT_MAX);
	//modelo.boundsMax = glm::vec3(-FLT_MAX);

	// Bucle de carga
	for (unsigned int n = 0; n < sc->mNumMeshes; ++n) {
		unsigned int* faceArray;
		const aiMesh* mesh = sc->mMeshes[n];

		if (mesh->mPrimitiveTypes != aiPrimitiveType_TRIANGLE) continue; //Ignora si hay alguna primitiva que no sea un triángulo

		// Reserva memoria y cuando termina la reserva me devuelve un puntero. Fuerzo que ese puntero sea un unsigned int
		faceArray = (unsigned int*)malloc(sizeof(unsigned int) * mesh->mNumFaces * 3);
		unsigned int faceIndex = 0;

		float* vertexArray = NULL;
		unsigned int vertexIndex = 0;
		unsigned int normalIndex = 0;

		// Para rellenar los triángulos
		if (mesh->HasFaces()) {
			for (unsigned int t = 0; t < mesh->mNumFaces; ++t) {
				const aiFace* face = &mesh->mFaces[t];
				memcpy(&faceArray[faceIndex], face->mIndices, 3 * sizeof(unsigned int));
				faceIndex += 3;
			}
		}

		if (mesh->HasPositions()) {
			vertexArray = (float*)malloc(sizeof(float) * mesh->mNumVertices * 3);

			for (unsigned int k = 0; k < mesh->mNumVertices; ++k) {
				const aiVector3D* vertex = &mesh->mVertices[k];
				memcpy(&vertexArray[vertexIndex], &float(vertex->x), sizeof(float));
				memcpy(&vertexArray[vertexIndex + 1], &float(vertex->y), sizeof(float));
				memcpy(&vertexArray[vertexIndex + 2], &float(vertex->z), sizeof(float));
				vertexIndex += 3; // Strife (avance de 3)
			}
		}

		// Array de normales
		float* normalArray = NULL;
		if (mesh->HasNormals()) {
			normalArray = (float*)malloc(sizeof(float) * mesh->mNumVertices * 3);
			for (unsigned int k = 0; k < mesh->mNumVertices; ++k) {
				const aiVector3D* a_normal = &mesh->mNormals[k];
				memcpy(&normalArray[normalIndex], &float(a_normal->x), sizeof(float));
				memcpy(&normalArray[normalIndex + 1], &float(a_normal->y), sizeof(float));
				memcpy(&normalArray[normalIndex + 2], &float(a_normal->z), sizeof(float));
				normalIndex += 3;
			}
		}

		// Array de oordenadas de textura: 2 valores (u, v) por vértice. Solo usamos el primer juego (el 0)
		float* texCoordArray = NULL;
		if (mesh->HasTextureCoords(0)) {
			texCoordArray = (float*)malloc(sizeof(float) * mesh->mNumVertices * 2);
			for (unsigned int k = 0; k < mesh->mNumVertices; ++k) {
				texCoordArray[2 * k] = mesh->mTextureCoords[0][k].x;
				texCoordArray[2 * k + 1] = mesh->mTextureCoords[0][k].y;
			}
		}

		// Array de tangentes 
		float* tangentArray = NULL;
		if (mesh->HasTangentsAndBitangents()) {
			tangentArray = (float*)malloc(sizeof(float) * mesh->mNumVertices * 3);
			for (unsigned int k = 0; k < mesh->mNumVertices; ++k) {
				tangentArray[3 * k] = mesh->mTangents[k].x;
				tangentArray[3 * k + 1] = mesh->mTangents[k].y;
				tangentArray[3 * k + 2] = mesh->mTangents[k].z;
			}
		}

		// Creamos el objeto
		int id = createObj(
			mesh->mNumFaces,
			mesh->mNumVertices,
			faceArray,
			vertexArray,
			0, // color
			normalArray,
			texCoordArray,
			tangentArray
		);

		// Liberamos la memoria dado que los datos ya se han copiado a la GPU
		free(faceArray);
		free(vertexArray);
		free(normalArray);
		free(texCoordArray);
		free(tangentArray);

		addColorTex(id, colorTex.c_str()); //Textura de color (difusa) de todas las mallas del modelo
		if (!emiTex.empty()) // Si no hay textura de emisivas, se usa una por defecto
			addEmissiveTex(id, emiTex.c_str());
		else
			addEmissiveTex(id, texBlackDefault.c_str());
		if (!normalTex.empty()) // Ídem para normales
			addNormalTex(id, normalTex.c_str());
		else
			addNormalTex(id, texNormalDefault.c_str());
		if (!specularTex.empty()) // Ídem para especular
			addSpecularTex(id, specularTex.c_str());
		if (!auxiliarTex.empty()) // Si no hay textura auxiliar, usamos el color (para la iluminación en el shader)
			addAuxiliarTex(id, auxiliarTex.c_str());
		else
			addAuxiliarTex(id, colorTex.c_str());

		modelo.ids.push_back(id); //Guardamos el ID de cada malla

		// Ampliamos la AABB local con los vértices de todas las mallas del modelo
		/*if (mesh->HasPositions()) {
			for (unsigned int k = 0; k < mesh->mNumVertices; ++k) {
				glm::vec3 v(mesh->mVertices[k].x, mesh->mVertices[k].y, mesh->mVertices[k].z);
				modelo.boundsMin = glm::min(modelo.boundsMin, v);
				modelo.boundsMax = glm::max(modelo.boundsMax, v);
			}
		}
		*/
	}

	// Creamos la primera copia del modelo (la "original")
	Instance inst;
	inst.position = position * scaleValue;
	inst.originalPosition = inst.position;
	inst.rotation = rotation;
	inst.scale = glm::vec3(scaleValue);
	modelo.instances.push_back(inst);

	models.push_back(modelo);
	updateModel(models.back()); // Dibuja el objeto en la posicion y escalado que se le ha dado

	return true;
}

int createObj(unsigned int nTriangles, unsigned int nVertex,
	const unsigned int* triangleIdx, const float* vertexPos,
	const float* vertexColor, const float* vertexNormal,
	const float* vertexTexCoord, const float* vertexTangent) {

	Mesh m;
	m.nIndex = nTriangles * 3; // Cada vértice será el número de triángulos * 3

	// Generamos y enlazamos el VAO de la malla
	glGenVertexArrays(1, &m.vao);
	glBindVertexArray(m.vao);

	// Para cada atributo se creará un buffer solo si el shader usa el atributo (loc != -1) y hay datos (no NULL)
	auto attrib = [&](int loc, const float* data, int comps, unsigned int& vbo) {
		if (loc == -1 || data == NULL) {
			return;
		}

		glGenBuffers(1, &vbo); // Crea un buffer vacío
		glBindBuffer(GL_ARRAY_BUFFER, vbo); // Enlaza el buffer creado
		glBufferData(GL_ARRAY_BUFFER, nVertex * comps * sizeof(float), data, GL_STATIC_DRAW); // Copia los datos de la CPU en la GPU. Tamaño = Vértices * componentes * 4 bytes
		glVertexAttribPointer(loc, comps, GL_FLOAT, GL_FALSE, 0, 0); // El atributo loc lee comps por vértice del buffer bindenado hasta ahora
		glEnableVertexAttribArray(loc); // Activamos el canal para que el shader lo peuda leer

		};

	// -- Atributos a leer para crear buffers --
	attrib(inPos, vertexPos, 3, m.vbos[0]); // loc = inPos (localización); data = vertexPos (si tiene datos en el shader se usa); comps = 3 (número de componentes, es un vec3)
	attrib(inColor, vertexColor, 3, m.vbos[1]);
	attrib(inNormal, vertexNormal, 3, m.vbos[2]);
	attrib(inTexCoord, vertexTexCoord, 2, m.vbos[3]); // aquí comps = 2 porque solo son 2 coordenadas
	attrib(inTangent, vertexTangent, 3, m.vbos[4]);

	// -- Buffer de índices --
	glGenBuffers(1, &m.vbos[5]); // Posición 5 = índices
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.vbos[5]);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, m.nIndex * sizeof(unsigned int), triangleIdx, GL_STATIC_DRAW);

	glBindVertexArray(0);

	meshes.push_back(m);
	return (int)meshes.size() - 1; // Id de la posición en el vector
}

void addColorTex(int id, const char* file) {
	meshes[id].colorTex = loadTex(file);
}

void addEmissiveTex(int id, const char* file) {
	meshes[id].emiTex = loadTex(file);
}

void addNormalTex(int id, const char* file) {
	meshes[id].normalTex = loadTex(file);
}

void addSpecularTex(int id, const char* file) {
	meshes[id].specularTex = loadTex(file);
}

void addAuxiliarTex(int id, const char* file) {
	meshes[id].auxiliarTex = loadTex(file);
}


// ---------------------- MATRIZ DE MODELO ----------------------
glm::mat4 modelMatrix(const Instance& inst) {
	glm::mat4 mat = glm::translate(glm::mat4(1.0f), inst.position); // Traslación
	mat = glm::rotate(mat, glm::radians(inst.rotation.x), glm::vec3(1.0f, 0.0f, 0.0f)); // Rotación (X)
	mat = glm::rotate(mat, glm::radians(inst.rotation.y), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotación (Y)
	mat = glm::rotate(mat, glm::radians(inst.rotation.z), glm::vec3(0.0f, 0.0f, 1.0f)); // Rotación (Z)
	mat = glm::scale(mat, inst.scale); // Escalado
	return mat;
}

void updateInstance(Instance& inst) {
	inst.modelMat = modelMatrix(inst);
}
void updateModel(Model& m) {
	for (Instance& inst : m.instances) // Cada copia tiene su propia matriz
		updateInstance(inst);
}

// ---------------------- CREACIÓN DE INSTANCIAS ----------------------
int createInstance(int modelIndex, glm::vec3 pos) {
	Model& m = models[modelIndex]; // Copia del modelo a instanciar

	Instance inst = m.instances[0]; // Copia del modelo original, del primero [0]
	inst.position = pos;
	inst.originalPosition = pos;
	updateInstance(inst);

	m.instances.push_back(inst);
	return (int)m.instances.size() - 1; // Índice de la copia dentro de m.instances
}

// ---------------------- SKYBOX ----------------------
void createSkybox() {
	// Copiamos los indices y los giramos (0,1,2 -> 0,2,1) para que las caras miren hacia dentro
	std::vector<unsigned int> indices(cubeTriangleIndex, cubeTriangleIndex + cubeNTriangleIndex * 3);
	for (size_t i = 0; i < indices.size(); i += 3)
		std::swap(indices[i + 1], indices[i + 2]);

	// Normales hacia dentro
	std::vector<float> normales(cubeVertexNormal, cubeVertexNormal + cubeNVertex * 3);
	for (float& n : normales)
		n = -n;

	int id = createObj(cubeNTriangleIndex, cubeNVertex, indices.data(),
		cubeVertexPos, cubeVertexColor, normales.data(), cubeVertexTexCoord, cubeVertexTangent);

	// Texturas 
	addColorTex(id, texBlackDefault.c_str());
	addAuxiliarTex(id, texBlackDefault.c_str());
	addEmissiveTex(id, "../3D_assets/nightSky.png");
	addSpecularTex(id, texBlackDefault.c_str());
	addNormalTex(id, texNormalDefault.c_str());

	Model skybox;
	skybox.ids.push_back(id);

	Instance inst;
	inst.scale = glm::vec3(15.0f);
	skybox.instances.push_back(inst);

	models.push_back(skybox);
	updateModel(models.back());
}
