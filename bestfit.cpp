 #include "bestfit.h"
#include "rounrobin.h"

// Constructor
MejorAjuste::MejorAjuste(int memoriaMB) {

    memTotal = memoriaMB * 1024;

    memoria.push_back({0, memTotal, nullptr});
}

// Conectar con Round Robin
void MejorAjuste::conectarRoundRobin(Roundrobin* r) {
    rr = r;
}

// Buscar el hueco mas pequeño donde quepa el proceso
bool MejorAjuste::BestFit(Proceso* p) {

    int posicion = -1;

    for (int i = 0; i < memoria.size(); i++) {

        if (memoria[i].proceso == nullptr &&
            memoria[i].tamano >= p->getTamano()) {

            if (posicion == -1 ||
                memoria[i].tamano < memoria[posicion].tamano) {

                posicion = i;
            }
        }
    }

    if (posicion == -1) {
        cout << "Proseso en espera:  " << p->getID() << endl;
        return false;
    }


    int sobrante = memoria[posicion].tamano - p->getTamano();

    if (sobrante > 0) {

        int inicioNuevo = memoria[posicion].inicio + p->getTamano();

        memoria[posicion].tamano = p->getTamano();

        memoria.insert(
            memoria.begin() + posicion + 1,
            {inicioNuevo, sobrante, nullptr}
        );
    }

    // Asignar el proceso
    memoria[posicion].proceso = p;

    cout << "Entra Proceso [" << p->getID() << ", " << p->getTamano() << ", " << p->getTiempores() << "]" << endl;

    mostrar();

    // Enviar proceso a Round Robin
    if (rr != nullptr) {
        rr->agregarProceso(p);
    }

    return true;
}

void MejorAjuste::huecosjuntos() {
    int p= -1;
    for (int i = 0; i < memoria.size() - 1; i++) {

        if (memoria[i].proceso == nullptr &&
            memoria[i + 1].proceso == nullptr) {
            memoria[i].tamano += memoria[i + 1].tamano;

            memoria.erase(memoria.begin() + i + 1);

            i--;
            p=1;
        }
    }
    if(p!= -1){
        cout <<  "Condensando huecos\n" ;
        mostrar();
    }
}

void MejorAjuste::FIFO() {

    while (!pendientes.empty()) {

        Proceso* p = pendientes.front();

        if (p->getTamano() <= 0 || p->getTamano() > memTotal) {
            pendientes.pop();
            continue;
        }

        if (!BestFit(p)) {
            return;
        }

        pendientes.pop();
    }
}

void MejorAjuste::pedirMem(Proceso* p) {
    if (p == nullptr) {
        return;
    }

    pendientes.push(p);
    FIFO();
}


void MejorAjuste::liberarProceso(int id) {

    for (int i = 0; i < memoria.size(); i++) {

        if (memoria[i].proceso != nullptr &&
            memoria[i].proceso->getID() == id) {

            memoria[i].proceso = nullptr;
                 
            mostrar();
            huecosjuntos();
            

            return;
        }
    }
}

void MejorAjuste::mostrar() {

    for (int i = 0; i < memoria.size(); i++) {

        if (memoria[i].proceso != nullptr) {
            cout << "[" << memoria[i].proceso->getID() << ", " << memoria[i].tamano << ", "
            << memoria[i].proceso->getTiempores() << "]";

        } 
        else {
            cout << "[0, " << memoria[i].tamano << ", 0]";
        }
    }

    cout << endl;
}