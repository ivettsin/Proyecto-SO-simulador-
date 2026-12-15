#include "bestfit.h"
#include "rounrobin.h"
#include "vista.h"
#include <string>
#include <queue>

using namespace std;

// Constructor
MejorAjuste::MejorAjuste(int memoriaMB) {
    memTotal = memoriaMB * 1024;
    memoria.push_back({0, memTotal, nullptr});
}

// Conectar con Round Robin
void MejorAjuste::conectarRoundRobin(Roundrobin* r) {
    rr = r;
}

// datos para la interfaz 
vector<Celda> MejorAjuste::instantanea() const {
    vector<Celda> v;
    for (size_t i = 0; i < memoria.size(); i++) {
        Proceso* p = memoria[i].proceso;
        if (p != nullptr)
            v.push_back(Celda(memoria[i].inicio, memoria[i].tamano, p->getID(), p->getTamano(), p->getTiempores()));
        else
            v.push_back(Celda(memoria[i].inicio, memoria[i].tamano));
    }
    return v;
}

vector<Celda> MejorAjuste::enEspera() const {
    vector<Celda> v;
    queue<Proceso*> aux = pendientes;
    while (!aux.empty()) {
        Proceso* p = aux.front();
        aux.pop();
        v.push_back(Celda(0, 0, p->getID(), p->getTamano(), p->getTiempores()));
    }
    return v;
}

// Buscar el hueco mas pequeno donde quepa el proceso.
bool MejorAjuste::BestFit(Proceso* p) {
    int tam = p->getTamano();
    string P = "P" + to_string(p->getID());
    int posicion = -1;
    int ms = memoria.size() > 20 ? 60 : 250;  // si hay muchos bloques, mas rapido

    for (size_t i = 0; i < memoria.size(); i++) {
        if (memoria[i].proceso == nullptr && memoria[i].tamano >= tam &&
            (posicion == -1 || memoria[i].tamano < memoria[posicion].tamano)) {
            posicion = (int)i;
        }
        Resalte r;
        r.buscando = memoria[i].inicio;                       // amarillo: el que se revisa
        if (posicion != -1) r.mejor = memoria[posicion].inicio;  // morado: mejor hasta ahora
        vista().anima(r, ms);
    }

    if (posicion == -1) {
        return false;  // no cabe
    }

    // Marcar el elegido (verde)
    Resalte elegido;
    elegido.elegido = memoria[posicion].inicio;
    vista().anima(elegido, 800);

    int sobrante = memoria[posicion].tamano - tam;
    if (sobrante > 0) {
        int inicioNuevo = memoria[posicion].inicio + tam;
        memoria[posicion].tamano = tam;
        memoria.insert(memoria.begin() + posicion + 1, {inicioNuevo, sobrante, nullptr});
    }

    // Asignar el proceso
    memoria[posicion].proceso = p;

    Resalte entra;
    entra.elegido = memoria[posicion].inicio;
    vista().paso(entra, "Entra proceso " + P, 600);

    // Enviar proceso a Round Robin
    if (rr != nullptr) {
        rr->agregarProceso(p);
    }
    return true;
}

void MejorAjuste::huecosjuntos() {
    bool unio = false;
    for (int i = 0; i < (int)memoria.size() - 1; i++) {
        if (memoria[i].proceso == nullptr && memoria[i + 1].proceso == nullptr) {
            Resalte r;
            r.dividido = memoria[i].inicio;
            r.buddyNuevo = memoria[i + 1].inicio;
            if (!unio) vista().paso(r, "Condensando huecos", 450);
            else       vista().anima(r, 450);
            memoria[i].tamano += memoria[i + 1].tamano;
            memoria.erase(memoria.begin() + i + 1);
            i--;
            unio = true;
        }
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
    for (size_t i = 0; i < memoria.size(); i++) {
        if (memoria[i].proceso != nullptr && memoria[i].proceso->getID() == id) {
            memoria[i].proceso = nullptr;
            vista().paso(Resalte(), "Se libera proceso P" + to_string(id), 400);
            huecosjuntos();
            return;
        }
    }
}