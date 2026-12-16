#include "buddysystem.h"
#include "rounrobin.h"
#include "vista.h"
#include <string>
#include <queue>
#include <algorithm>

using namespace std;

// Constructor
BuddySystem::BuddySystem(int memoria) {
    memoriaTotal = memoria * 1024;
    divisionMinima = 32;
    bloques.push_back({0, memoriaTotal, nullptr});
}

// Conectar con Round Robin
void BuddySystem::conectarRoundRobin(Roundrobin* r) {
    rr = r;
}

// datos para la interfaz 
vector<Celda> BuddySystem::instantanea() const {
    vector<Celda> v;

    for (size_t i = 0; i < bloques.size(); i++) {
        Proceso* p = bloques[i].proceso;

        if (p != nullptr)
            v.push_back(Celda(bloques[i].inicio, bloques[i].tamano, p->getID(), p->getTamano(), p->getTiempores()));
        else
            v.push_back(Celda(bloques[i].inicio, bloques[i].tamano));
    }

    sort(v.begin(), v.end(), [](const Celda& a, const Celda& b) {
        return a.inicio < b.inicio;
    });

    return v;
}

vector<Celda> BuddySystem::enEspera() const {
    vector<Celda> v;
    queue<Proceso*> aux = pendientes;

    while (!aux.empty()) {
        Proceso* p = aux.front();
        aux.pop();

        if (p == enAsignacion) continue;

        v.push_back(Celda(0, 0, p->getID(), p->getTamano(), p->getTiempores()));
    }

    return v;
}

int BuddySystem::calcularBloque(int solicitado) {
    int tamano = divisionMinima;

    while (tamano < solicitado) {
        tamano *= 2;
    }

    return tamano;
}

void BuddySystem::ordenarBloques() {
    sort(bloques.begin(), bloques.end(),[](Bloque a, Bloque b) {return a.inicio < b.inicio;});
}

void BuddySystem::nuevoProceso(Proceso* p) {
    pendientes.push(p);
    asignarMemoria();
}

void BuddySystem::asignarMemoria() {
    while (!pendientes.empty()) {
        Proceso* p = pendientes.front();
        int solicitado = p->getTamano();

        if (solicitado <= 0) {
            pendientes.pop();
            continue;
        }

        int necesario = calcularBloque(solicitado);

        if (necesario > memoriaTotal) {
            pendientes.pop();
            continue;
        }

        string P = "P" + to_string(p->getID());
        enAsignacion = p;

        // Buscar el bloque libre más pequeño 
        int posicion = -1;

        for (size_t i = 0; i < bloques.size(); i++) {
            if (bloques[i].proceso == nullptr && bloques[i].tamano >= necesario) {

                if (posicion == -1 || bloques[i].tamano < bloques[posicion].tamano ||
                    (bloques[i].tamano == bloques[posicion].tamano && bloques[i].inicio < bloques[posicion].inicio)) {
                    posicion = (int)i;
                }

                Resalte r;
                r.buscando = bloques[i].inicio;
                r.mejor = bloques[posicion].inicio;

                vista().anima(r, 250);
            }
        }

        if (posicion == -1) {
            enAsignacion = nullptr;
            return;
        }

        // Marcar el bloque elegido antes de dividirlo
        Resalte elegido;
        elegido.elegido = bloques[posicion].inicio;
        vista().anima(elegido, 500);

        // Dividir el bloque hasta obtener el tamaño necesario
        while (bloques[posicion].tamano > necesario) {
            int mitad = bloques[posicion].tamano / 2;
            int ini = bloques[posicion].inicio;

            Resalte antes;
            antes.dividido = ini;
            vista().anima(antes, 600);

            bloques[posicion].tamano = mitad;
            bloques.push_back({ini + mitad, mitad, nullptr});

            Resalte despues;
            despues.dividido = ini;
            despues.buddyNuevo = ini + mitad;
            vista().anima(despues, 700);
        }

        // Asignar el proceso
        int ini = bloques[posicion].inicio;
        bloques[posicion].proceso = p;

        ordenarBloques();

        int nBloque = 1;

        for (size_t q = 0; q < bloques.size(); ++q) {
            if (bloques[q].inicio == ini) {
                nBloque = (int)q + 1;
                break;
            }
        }

        Resalte entra;
        entra.elegido = ini;

        vista().admitido(p->getID());
        vista().paso(entra, "Entra proceso " + P + " a bloque " + to_string(nBloque), 800);

        // Enviar el proceso a Round Robin
        if (rr != nullptr) {
            rr->agregarProceso(p);
        }

        pendientes.pop();
        enAsignacion = nullptr;
    }
}

void BuddySystem::liberarMemoria(int id) {
    for (size_t i = 0; i < bloques.size(); i++) {
        if (bloques[i].proceso != nullptr && bloques[i].proceso->getID() == id) {

            int inicio = bloques[i].inicio;
            int tamano = bloques[i].tamano;

            bloques[i].proceso = nullptr;

            vista().paso(Resalte(), "Se libera proceso P" + to_string(id), 400);

            unirBloques(inicio, tamano);
            return;
        }
    }
}

void BuddySystem::unirBloques(int inicio, int tamano) {
    int fusiones = 0;

    while (tamano < memoriaTotal) {
        int buddy = inicio ^ tamano;
        int posicion = -1;

        // Buscar el bloque compañero
        for (size_t i = 0; i < bloques.size(); i++) {
            if (bloques[i].inicio == buddy &&
                bloques[i].tamano == tamano &&
                bloques[i].proceso == nullptr) {

                posicion = (int)i;
                break;
            }
        }

        if (posicion == -1) {
            break;
        }

        // Buscar el bloque actual
        int actual = -1;

        for (size_t i = 0; i < bloques.size(); i++) {
            if (bloques[i].inicio == inicio &&
                bloques[i].tamano == tamano &&
                bloques[i].proceso == nullptr) {

                actual = (int)i;
                break;
            }
        }

        if (actual == -1) {
            break;
        }

        Resalte r;
        r.dividido = min(inicio, buddy);
        r.buddyNuevo = max(inicio, buddy);

        if (fusiones == 0)
            vista().paso(r, "Condensando huecos", 700);
        else
            vista().anima(r, 700);

        // Eliminar ambos bloques
        int mayor = max(actual, posicion);
        int menor = min(actual, posicion);

        bloques.erase(bloques.begin() + mayor);
        bloques.erase(bloques.begin() + menor);

        // Crear el bloque unido
        inicio = min(inicio, buddy);
        tamano *= 2;

        bloques.push_back({inicio, tamano, nullptr});
        fusiones++;

        ordenarBloques();

        Resalte unido;
        unido.elegido = inicio;
        vista().anima(unido, 450);
    }

    ordenarBloques();
}