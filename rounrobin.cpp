#include "rounrobin.h"
#include "buddysystem.h"
#include "bestfit.h"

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

    if (q > 0 && q <= quantumMax) {
        quantum = q;
    }
    else {
        cout << "ERROR: Quantum no valido.\n";
    }
}

void Roundrobin::agregarProceso(Proceso* p) {
    cola.push(p);
}

void Roundrobin::ejecutar() {

    if (quantum <= 0 || cola.empty())
        return;

    Proceso* p = cola.front();
    cola.pop();

    cout << "\nAtendiendo proceso: [" << p->getID() << ", " << p->getTamano() << ", " << p->getTiempores() << "]\n";
    if (p->getTiempores() > quantum) {
        p->setTiempores(p->getTiempores() - quantum);
        cola.push(p);
    }
    else {
        p->setTiempores(0);
        cout << "Descargando proceso: [" << p->getID() << ", " << p->getTamano() << ", " << p->getTiempores() << "]\n";

        if (Colocacion == true) {
            if (bf != nullptr)
                bf->liberarProceso(p->getID());
        }
        else {
            if (buddy != nullptr)
                buddy->liberarMemoria(p->getID());
        }
    }
    mostrarCola();
}

void Roundrobin::mostrarCola() {
    queue<Proceso*> aux = cola;

    cout << "Lista RR: ";
    if (aux.empty())
        return;

    while (!aux.empty()) {
        cout << "[" << aux.front()->getID() << ", " << aux.front()->getTamano() << ", " << aux.front()->getTiempores() << "] ";
        aux.pop();
    }

    cout << endl;
}
