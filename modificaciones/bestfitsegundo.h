
#pragma once

#include "Procesos.h"
#include <iostream>
#include <vector>
#include <queue>

using namespace std;


class MejorAjuste {
private:

    #define PARTICION 32
    int memoriaTotal;

    struct Bloque {
        int inicio;
        int tamano;
        Proceso* proceso;
    };

    vector<Bloque> memoria;
    queue<Proceso*> pendientes;


    void huecosjuntos();

public:

    MejorAjuste(int KB);

    void nuevoProceso(Proceso* p);

    bool BestFit(Proceso* proceso);

    void asignarMemoria();

    void liberarProceso(int id);

    void mostrar();

    void mostrarPendientes();
};

