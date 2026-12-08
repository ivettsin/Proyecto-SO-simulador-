#pragma once

#include "Procesos.h"
#include <iostream>
#include <queue>

using namespace std;

//class buddy;
// clase de mejor ajuste

class Roundrobin {
private:
    bool Colocación; // true = Mejor Ajuste, false = Buddy System
    
    // bf 
    //buddy 

    queue<Proceso*> cola;
    int quantum;
    int quantumMax;



public:
    Roundrobin(int qMax): quantum(0), quantumMax(qMax) {}

   

    void setColocacion(bool c) {
        Colocación = c;
    }

    void setQuantum(int q);

    void agregarProceso(Proceso* p);

    void ejecutar();

    void mostrarCola();
};