#include "rounrobin.h"
#include "buddysystem.h"
#include "bestfit.h"
#include "vista.h"
#include <string>
#include <queue>
#include <algorithm>

using namespace std;

void Roundrobin::conectarBuddy(BuddySystem* b) {
    buddy = b;
}

void Roundrobin::conectarMejorAjuste(MejorAjuste* m) {
    bf = m;
}

void Roundrobin::setColocacion(bool c) {
    Colocacion = c;
}

void Roundrobin::setQuantum(int q) {
    if (q > 0 && q <= quantumMax) 
        quantum = q;
    else 
        vista().log("ERROR: Quantum no valido.");
}

void Roundrobin::agregarProceso(Proceso* p) {
    cola.push(p);
}

// dto para la interfaz
vector<Celda> Roundrobin::colaRR() const {
    vector<Celda> v;
    queue<Proceso*> aux = cola;

    while (!aux.empty()) {
        Proceso* p = aux.front();
        aux.pop();

        v.push_back(Celda(0, 0, p->getID(), p->getTamano(), p->getTiempores()));
    }

    return v;
}

bool Roundrobin::ejecutar() {
    if (quantum <= 0 || cola.empty()) {
        vista().cpuActivo = false;
        return false;
    }

    Proceso* p = cola.front();
    cola.pop();

    int id = p->getID();
    int tam = p->getTamano();
    int antes = p->getTiempores();
    string P = "P" + to_string(id);

    vista().cpuActivo = true;
    vista().cpu = Celda(0, 0, id, tam, antes);
    vista().paso(Resalte(), "Se atiende proceso " + P, 600);

    int ut = min(antes, quantum);  // unidades de CPU consumidas en este turno

    // La memoria se mide mientras el proceso la ocupa
    if (vista().muestra)
        vista().muestra(ut);

    vista().est.reloj += ut;

    if (antes > quantum) {
        p->setTiempores(antes - quantum);
        cola.push(p);

        // Vuelve al final de la cola
        vista().cpu = Celda(0, 0, id, tam, antes - quantum);
        vista().anima(Resalte(), 500);

        return false;
    }
    else {
        p->setTiempores(0);
        vista().cpu = Celda(0, 0, id, tam, 0);

        Estadisticas& e = vista().est;
        e.atendidos++;
        e.sumaRetorno += e.reloj - e.llegada[id];
        e.sumaServicio += p->getTiempotot();

        if (Colocacion == true) {
            if (bf != nullptr)
                bf->liberarProceso(id);
        }
        else {
            if (buddy != nullptr)
                buddy->liberarMemoria(id);
        }

        vista().cpuActivo = false;
        return true;
    }
}