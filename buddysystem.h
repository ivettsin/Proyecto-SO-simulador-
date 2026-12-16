#pragma once

#include "Procesos.h"
#include "vista.h"
#include <iostream>
#include <vector>
#include <queue>

using namespace std;

class Roundrobin;

class BuddySystem {
private:

    struct Bloque {
        int inicio;
        int tamano;
        Proceso* proceso;
    };

    Roundrobin* rr = nullptr;

    int memoriaTotal;
    int divisionMinima;

    vector<Bloque> bloques;
    queue<Proceso*> pendientes;
    Proceso* enAsignacion = nullptr;   // proceso al que se le esta buscando bloque (aun no esta 'esperando')

    int calcularBloque(int solicitado);

    void ordenarBloques();

public:
    int idEnAsignacion() const { return enAsignacion ? enAsignacion->getID() : 0; }
    vector<Celda> instantanea() const;
    vector<Celda> enEspera() const;

    BuddySystem(int memoria);

    void conectarRoundRobin(Roundrobin* r);

    void nuevoProceso(Proceso* p);

    void asignarMemoria();

    void liberarMemoria(int id);

    void unirBloques(int inicio, int tamano);
};