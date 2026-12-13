#include "bestfit.h"
#include "rounrobin.h"


// Constructor
MejorAjuste::MejorAjuste(int KB) {
    memoriaTotal=KB*1024;
    memoria.clear();
    memoria.push_back({0, memoriaTotal, nullptr});
}


void MejorAjuste::conectarRoundRobin(Roundrobin* r) {
    rr = r;
}


bool MejorAjuste::BestFit(Proceso* proceso) {


    int mejor = -1;

    for (int i = 0; i < memoria.size(); i++) {

        if (memoria[i].proceso == nullptr &&
            memoria[i].tamano >= proceso->getTamano()) {

            if (mejor == -1 ||
                memoria[i].tamano < memoria[mejor].tamano) {

                mejor = i;
            }
        }
    }

    if (mejor == -1) {
        return false;
    }

    int bloqueOrig = memoria[mejor].tamano;
    int sobrante = bloqueOrig - proceso->getTamano();

    if (sobrante >= PARTICION) {

        memoria[mejor].tamano = proceso->getTamano();
        memoria[mejor].proceso = proceso;

        Bloque hueco = {
            memoria[mejor].inicio + proceso->getTamano(),
            sobrante,
            nullptr
        };

        memoria.insert(memoria.begin() + mejor + 1, hueco);
    }
    else {

        memoria[mejor].proceso = proceso;
    }

    return true;
}


void MejorAjuste::nuevoProceso(Proceso* p) {

    pendientes.push(p);
    asignarMemoria();
}


void MejorAjuste::asignarMemoria() {

    int cantidad = pendientes.size();

    for (int i = 0; i < cantidad; i++) {

        Proceso* p = pendientes.front();

        if(p->getTamano()> memoriaTotal){
            pendientes.pop();
            cout << "Proceso fuera de tam";
            return;
        }

        if (!BestFit(p)) {
            return;
        }

        cout << "Entra proceso ["<< p->getID() << "," << p->getTamano() << "," << p->getTiempores() << "]" << endl;
        pendientes.pop();

        // Agregar a Round Robin
        if (rr != nullptr) {
            rr->agregarProceso(p);
        }
    }
}



void MejorAjuste::huecosjuntos() {

    int i = 0;

    while (i + 1 < memoria.size()) {

        if (memoria[i].proceso == nullptr && memoria[i + 1].proceso == nullptr) {

            memoria[i].tamano += memoria[i + 1].tamano;

            memoria.erase(memoria.begin() + i + 1);
        }
        else {
            i++;
        }
    }
}



void MejorAjuste::liberarProceso(int id) {

    for (int i = 0; i < memoria.size(); i++) {

        if (memoria[i].proceso != nullptr && memoria[i].proceso->getID() == id) {

            memoria[i].proceso = nullptr;

            cout << "Condensando huecos" << endl;

            huecosjuntos();

            asignarMemoria();

            return;
        }
    }
}


void MejorAjuste::mostrar() {

    for (int i = 0; i < memoria.size(); i++) {

        if (memoria[i].proceso == nullptr) {

            cout << "[0,"<< memoria[i].tamano << ",0] ";
        }
        else {

            cout << "[" << memoria[i].proceso->getID() << "," << memoria[i].proceso->getTamano() << "," << memoria[i].proceso->getTiempores() << "] ";
        }
    }

    cout << endl;
}









