#include "buddysystem.h"
#include "rounrobin.h"

// Constructor
BuddySystem::BuddySystem(int memoria) {

    memoriaTotal = memoria *1024;
    divisionMinima = 32;

    bloques.push_back({0, memoriaTotal, nullptr});
}

// Conectar con Round Robin
void BuddySystem::conectarRoundRobin(Roundrobin* r) {
    rr = r;
}


int BuddySystem::calcularBloque(int solicitado) {

    int tamano = divisionMinima;

    while (tamano < solicitado) {
        tamano *= 2;
    }

    return tamano;
}


void BuddySystem::ordenarBloques() {

    sort(bloques.begin(), bloques.end(),
        [](Bloque a, Bloque b) {
            return a.inicio < b.inicio;
        });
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

       int posicion = -1;

        for (int i = 0; i < bloques.size(); i++) {

            if (bloques[i].proceso == nullptr && bloques[i].tamano >= necesario) {
                if (posicion == -1 || bloques[i].tamano < bloques[posicion].tamano ||
                    (bloques[i].tamano == bloques[posicion].tamano && bloques[i].inicio < bloques[posicion].inicio)) {
                    posicion = i;
                }
            }
        }

        if (posicion == -1) {
            cout << "Proseso en espera:  " << p->getID() << endl;
            return;
        }

        // Dividir el bloque hasta obtener el tamaño necesario
        while (bloques[posicion].tamano > necesario) {

            int mitad = bloques[posicion].tamano / 2;

            bloques[posicion].tamano = mitad;

            bloques.push_back({
                bloques[posicion].inicio + mitad,
                mitad,
                nullptr
            });
        }

        // Asignar el proceso
        bloques[posicion].proceso = p;
        cout << "Entra Proceso [" << p->getID()<< ", " << p->getTamano() << ",  " << p->getTiempores()  << "]" << endl;
        
        ordenarBloques();
        mostrarMemoria();

        // Enviar el proceso a Round Robin
        if (rr != nullptr) {
            rr->agregarProceso(p);
        }

        pendientes.pop();

    }
}


void BuddySystem::liberarMemoria(int id) {
    for (int i = 0; i < bloques.size(); i++) {
        if (bloques[i].proceso != nullptr && bloques[i].proceso->getID() == id) {
            
            int inicio = bloques[i].inicio;
            int tamano = bloques[i].tamano;

            bloques[i].proceso = nullptr;

            mostrarMemoria();
            unirBloques(inicio, tamano);

            return;
        }
    }

}

void BuddySystem::unirBloques(int inicio, int tamano) {

    while (tamano < memoriaTotal) {

        int buddy = inicio ^ tamano;
        int posicion = -1;

        // Buscar el bloque compañero
        for (int i = 0; i < bloques.size(); i++) {

            if (bloques[i].inicio == buddy && bloques[i].tamano == tamano && bloques[i].proceso == nullptr) {

                posicion = i;
                break;
            }
        }

        if (posicion == -1) {
            break;
        }

        // Buscar el bloque actual
        int actual = -1;

        for (int i = 0; i < bloques.size(); i++) {

            if (bloques[i].inicio == inicio &&
                bloques[i].tamano == tamano &&
                bloques[i].proceso == nullptr) {

                actual = i;
                break;
            }
        }

        if (actual == -1) {
            break;
        }

        // Eliminar ambos bloques
        int mayor = max(actual, posicion);
        int menor = min(actual, posicion);

        bloques.erase(bloques.begin() + mayor);
        bloques.erase(bloques.begin() + menor);

        // Crear el bloque unido
        inicio = min(inicio, buddy);
        tamano *= 2;

        bloques.push_back({
            inicio,
            tamano,
            nullptr
        });
    }
    cout <<  "Condensando huecos\n" ;
    ordenarBloques();
    mostrarMemoria();
}

void BuddySystem::mostrarMemoria() {

    for (int i = 0; i < bloques.size(); i++) {

        if (bloques[i].inicio == memoriaTotal / 2) {
            cout << " -- ";
        }    

        if (bloques[i].proceso != nullptr) {

            cout << "[" << bloques[i].proceso->getID()<< "," << bloques[i].proceso->getTamano() << "," 
            << bloques[i].proceso->getTiempores()  << "]";
        }
        else {

            cout << "[0," << bloques[i].tamano << ",0]";
        }
    }
    cout << endl;
}