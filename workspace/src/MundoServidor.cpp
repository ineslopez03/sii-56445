// Mundo.cpp: implementation of the CMundo class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
#include "glut.h"
#include<iostream>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
//Librerias para la memoria compartida
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include<sys/types.h>
#include<unistd.h>

#define PUERTO_SERVIDOR 8080

struct ArgsCliente{
       CMundo* mundo;
       int indice;
};
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundo::CMundo()
{
        puntos1=0;
        puntos2=0;
        fd=-1;
        datos_compartidos=nullptr;
        pthread_mutex_init(&mutex_clientes,NULL);
	Init();
}

CMundo::~CMundo()
{
   if(fd>=0) close(fd);
   pthread_mutex_lock(&mutex_clientes);
	for (size_t i = 0; i < conexiones.size(); i++) {
		conexiones[i].Close();
	}
	pthread_mutex_unlock(&mutex_clientes);
	socket_servidor.Close();
	pthread_mutex_destroy(&mutex_clientes);
}

void CMundo::InitGL()
{
	//Habilitamos las luces, la renderizacion y el color de los materiales
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	glMatrixMode(GL_PROJECTION);
	gluPerspective( 40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable (GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT) );

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen (mensaje );
	for (int i = 0; i < len; i++) 
	glutBitmapCharacter (GLUT_BITMAP_HELVETICA_18, mensaje[i] );
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable( GL_DEPTH_TEST );
}
void CMundo::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	/////////////////
	///////////
	//		AQUI EMPIEZA MI DIBUJO
	char cad[100];
	sprintf(cad,"Jugador1: %d",puntos1);
	print(cad,10,0,1,1,1);
	sprintf(cad,"Jugador2: %d",puntos2);
	print(cad,650,0,1,1,1);
	int i;
	for(i=0;i<paredes.size();i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	/////////////////
	///////////
	//		AQUI TERMINA MI DIBUJO
	////////////////////////////

	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundo:: OnTimer(int value)
{
size_t num_clientes = 0;
    pthread_mutex_lock(&mutex_clientes);
    num_clientes = nombres.size();
    pthread_mutex_unlock(&mutex_clientes);

    if (num_clientes < 2) {
        return;
    }	
// Actualizar datos compartidos y mover la raqueta según el bot
    if (datos_compartidos != nullptr) {
        datos_compartidos->esfera = esfera;
        datos_compartidos->raqueta1 = jugador1;
}
  	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);
	int i;
	for(i=0;i<paredes.size();i++)
	{
		paredes[i].Rebota(esfera);
		paredes[i].Rebota(jugador1);
		paredes[i].Rebota(jugador2);
	}

	jugador1.Rebota(esfera);
	jugador2.Rebota(esfera);
	if(fondo_izq.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=2+2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=2+2*rand()/(float)RAND_MAX;
		puntos2++;
                char mensaje[100];
                sprintf(mensaje, "Jugador 2 marca 1 punto, lleva un total de %d puntos.", puntos2);
                write(fd, mensaje, strlen(mensaje) + 1);
                if(puntos2>=3)
                {
                  close(fd);
                  exit(0);
                }
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;
		puntos1++;
                char mensaje[100];
                sprintf(mensaje, "Jugador 1 marca 1 punto, lleva un total de %d puntos.", puntos1);
                write(fd, mensaje, strlen(mensaje) + 1);                if(puntos1>=3)
                { 
                  close(fd);
                  exit(0);
                }

	} 
       char cad[200];
       memset(cad,0,sizeof(cad));
       sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
		esfera.centro.x, esfera.centro.y,
		jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
		jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
		puntos1, puntos2);
           pthread_mutex_lock(&mutex_clientes);
	for (size_t j = 0; j < conexiones.size(); j++) {
		conexiones[j].Send(cad, sizeof(cad));
	}
	pthread_mutex_unlock(&mutex_clientes);
}
void* hilo_gestion_conexiones(void* d)
{
    CMundo* p = (CMundo*) d;
    p->GestionaConexiones();
    return NULL; // Es buena práctica añadir el return en los hilos
}
void* hilo_comandos_cliente(void* d)
{
	ArgsCliente* args = (ArgsCliente*)d;
	args->mundo->RecibeComandosJugador(args->indice);
	delete args;
	return NULL;
}
void CMundo::Init()
{
	Plano p;
//pared inferior
	p.x1=-7;p.y1=-5;
	p.x2=7;p.y2=-5;
	paredes.push_back(p);

//superior
	p.x1=-7;p.y1=5;
	p.x2=7;p.y2=5;
	paredes.push_back(p);

	fondo_izq.r=0;
	fondo_izq.x1=-7;fondo_izq.y1=-5;
	fondo_izq.x2=-7;fondo_izq.y2=5;

	fondo_dcho.r=0;
	fondo_dcho.x1=7;fondo_dcho.y1=-5;
	fondo_dcho.x2=7;fondo_dcho.y2=5;

	//a la izq
	jugador1.g=0;
	jugador1.x1=-6;jugador1.y1=-1;
	jugador1.x2=-6;jugador1.y2=1;

	//a la dcha
	jugador2.g=0;
	jugador2.x1=6;jugador2.y1=-1;
	jugador2.x2=6;jugador2.y2=1;

        // Abrir la tubería en modo escritura
    fd = open("tuberia", O_WRONLY);
    if (fd < 0) {
        perror("No se pudo abrir la tuberia para escritura");
}
 // Crear un fichero para la memoria compartida
      int fd_mem = open("memoria", O_CREAT | O_RDWR, 0666);
    if (fd_mem == -1) {
        perror("Error al abrir/crear el fichero de memoria");
    }
    ftruncate(fd_mem, sizeof(DatosMemCompartida));
    char* direccion = (char*)mmap(NULL, sizeof(DatosMemCompartida), PROT_READ | PROT_WRITE, MAP_SHARED, fd_mem, 0);
    if (direccion == MAP_FAILED) {
        perror("Error en mmap desde tenis");
    }
    datos_compartidos = (DatosMemCompartida*)direccion;
    close(fd_mem);
    
    //Socket para múltiples clientes
    char ip[] = "127.0.0.1";
	if (socket_servidor.InitServer(ip, PUERTO_SERVIDOR) != 0) {
		std::cerr << "Error inicializando el servidor de sockets" << std::endl;
		exit(-1);
	}

	pthread_create(&hilo_conexiones, NULL, hilo_gestion_conexiones, this);
}

void CMundo::GestionaConexiones()
{
	while (true) {
		Socket nueva_conexion = socket_servidor.Accept();

		char nombre_cliente[100];
		memset(nombre_cliente, 0, sizeof(nombre_cliente));
		std::string nombre_str = "Cliente";
		if (nueva_conexion.Receive(nombre_cliente, sizeof(nombre_cliente)) > 0) {
			nombre_str = nombre_cliente;
		}

		pthread_mutex_lock(&mutex_clientes);
		int indice = (int)conexiones.size();
		conexiones.push_back(nueva_conexion);
		nombres.push_back(nombre_str);
		pthread_mutex_unlock(&mutex_clientes);

		std::cout << "Cliente conectado [" << indice << "]: " << nombre_str << std::endl;

		ArgsCliente* args = new ArgsCliente{this, indice};
		pthread_t tid;
		pthread_create(&tid, NULL, hilo_comandos_cliente, args);
		pthread_detach(tid);
	}
}

void CMundo::RecibeComandosJugador(int indice)
{
    while (true) {
        char cad[100];
        memset(cad, 0, sizeof(cad));

        pthread_mutex_lock(&mutex_clientes);
        if (indice < 0 || indice >= (int)conexiones.size()) {
            pthread_mutex_unlock(&mutex_clientes);
            break;
        }
        Socket sock_cliente = conexiones[indice];
        std::string nombre_cliente = (indice < (int)nombres.size()) ? nombres[indice] : "Cliente";
        pthread_mutex_unlock(&mutex_clientes);

        int r = sock_cliente.Receive(cad, sizeof(cad));
        if (r <= 0) {
            std::cout << "Cliente desconectado: " << nombre_cliente << std::endl;
            break;
        }

        unsigned char key = cad[0];
        if (key == 'w') jugador1.velocidad.y = 4;
        if (key == 's') jugador1.velocidad.y = -4;
        if (key == 'l') jugador2.velocidad.y = -4;
        if (key == 'o') jugador2.velocidad.y = 4;
    }
}
