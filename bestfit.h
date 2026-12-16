#pragma once
#include "Procesos.h"
#include "vista.h"
#include <vector>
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
    Proceso* enAsignacion = nullptr;   // proceso al que se le esta buscando bloque 

    bool BestFit(Proceso* p);

    void huecosjuntos();


public:
    int idEnAsignacion() const { return enAsignacion ? enAsignacion->getID() : 0; }
    vector<Celda> instantanea() const;
    vector<Celda> enEspera() const;

    void FIFO(); 
    
    MejorAjuste(int memoriaMB);

    void conectarRoundRobin(Roundrobin* r);

    void pedirMem(Proceso* p);

    void liberarProceso(int id);

};