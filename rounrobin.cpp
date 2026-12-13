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

bool Roundrobin::ejecutar() {

    if (quantum <= 0 || cola.empty())
        return false;

    Proceso* p = cola.front();
       
    cout << "Atendiendo proceso: [" << p->getID() << ", " << p->getTamano() << ", " << p->getTiempores() << "]\n";
    cola.pop();

    if (p->getTiempores() > quantum) {

        p->setTiempores(p->getTiempores() - quantum);
        cola.push(p);

        mostrarCola();

         if (Colocacion == true) {

            if (bf != nullptr)
                bf->mostrar();
        }
        else {

            if (buddy != nullptr)
                buddy->mostrarMemoria();
        }
        return false;
    }
    else {

        mostrarCola();
        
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
        return true;
    }

}

void Roundrobin::mostrarCola() {

    queue<Proceso*> aux = cola;
    if (aux.empty()){
        cout << "Lista RR: vacia\n ";
        return;
    }

    cout << "Lista RR: ";

    while (!aux.empty()) {

        cout << "[" << aux.front()->getID() << ", "<< aux.front()->getTamano() << ", " << aux.front()->getTiempores() << "] ";

        aux.pop();
    }

    cout << endl;
}
