#pragma once

#include "Procesos.h"
#include <iostream>
#include <vector>
#include <queue>

using namespace std;

class Roundrobin;

class MejorAjuste {
private:

    struct Bloque {
        int inicio;
        int tamano;
        Proceso* proceso;
    };

    Roundrobin* rr = nullptr;

    int memTotal;

    vector<Bloque> memoria;
    queue<Proceso*> pendientes;

    bool BestFit(Proceso* p);

    void huecosjuntos();


public:

    void FIFO(); 
    
    MejorAjuste(int memoriaMB);

    void conectarRoundRobin(Roundrobin* r);

    void pedirMem(Proceso* p);

    void liberarProceso(int id);

    void mostrar();
};