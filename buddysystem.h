#pragma once

#include "Procesos.h"
#include <algorithm>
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

    int calcularBloque(int solicitado);

    void ordenarBloques();

public:

    BuddySystem(int memoria);

    void conectarRoundRobin(Roundrobin* r);

    void nuevoProceso(Proceso* p);

    void asignarMemoria();

    void liberarMemoria(int id);

    void unirBloques(int inicio, int tamano);

    void mostrarMemoria();
};