#pragma once
#include "Procesos.h"
#include "vista.h"
#include <iostream>
#include <queue>

using namespace std;

class BuddySystem;
class MejorAjuste;

class Roundrobin {

private:

    bool Colocacion;

    MejorAjuste* bf = nullptr;
    BuddySystem* buddy = nullptr;

    queue<Proceso*> cola;

    int quantum;
    int quantumMax;

public:
    std::vector<Celda> colaRR() const;

    Roundrobin(int qMax) : quantum(0), quantumMax(qMax) {}

    void conectarBuddy(BuddySystem* b);

    void conectarMejorAjuste(MejorAjuste* m);

    void setColocacion(bool c);

    void setQuantum(int q);

    void agregarProceso(Proceso* p);

    bool ejecutar();
};