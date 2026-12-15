#pragma once
// Interfaz de texto (ANSI) para la simulacion de planificacion.
#include <iostream>
#include <sstream>
#include <vector>
#include <deque>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <thread>
#include <chrono>
#include <sys/ioctl.h>
#include <unistd.h>
#include "vista.h"

using namespace std;

class Config {
public:
    int mem = 0;
    int tamMax = 0;
    int quantumMax = 0;
    int quantum = 0;
    bool bestFit = true;  // true = Mejor Ajuste, false = Buddy System
};

class Fila {
public:
    int id, tam, total, rest;
    string estado;
};

class Interfaz {
public:

    const string RST = "\033[0m";
    const string NEG = "\033[1m";
    const int ANCHO = 100;                 
    const int LW = 78;                     
    const int RW = 40;                     
    const int COLS_MIN = 140;              // la simulacion se ajusta al ancho real de la terminal
    const int FILAS_MIN = 34;


    const int C_LIBRE   = 218;  // rosa
    const int C_OCUPADO = 153;  // azul 
    const int C_FRAG    = 183;  // morado
    const int C_BUSCA   = 227;  // amarillo     
    const int C_MEJOR   = 141;  // morado fuerte 
    const int C_ELEGIDO = 120;  // verde      
    const string ROSA   = "\033[38;5;205m";   // rosa fuerte (titulos)
    const string BORDE  = "\033[38;5;141m";   // morado (bordes de las cajas)

    const bool ESCALA_LOG = true;



    int largoVisible(const string& s) {
        int n = 0;
        for (size_t i = 0; i < s.size();) {
            if (s[i] == '\033') { while (i < s.size() && s[i] != 'm') i++; i++; }
            else { if ((s[i] & 0xC0) != 0x80) n++; i++; }
        }
        return n;
    }
    
    string rellenar(const string& s, int w) {
        return s + string(max(0, w - largoVisible(s)), ' ');
    }

    string centrar(const string& s, int w) {
        int l = largoVisible(s), izq = max(0, (w - l) / 2);
        return string(izq, ' ') + s + string(max(0, w - l - izq), ' ');
    }

    string recortar(const string& s, int w) {  
        string o; int n = 0;
        for (size_t i = 0; i < s.size() && n < w; n++) {
            unsigned char c = s[i];
            int len = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
            o += s.substr(i, len); i += len;
        }
        return o;
    }

    string rep(const string& s, int n) {
        string r;
        for (int i = 0; i < n; i++) r += s;
        return r;
    }

    string color(int bg, const string& t) {
        return "\033[48;5;" + to_string(bg) + "m\033[38;5;0m" + t + RST;
    }

    void limpiar() { cout << "\033[2J\033[H"; }

    vector<string> envolver(const string& s, int w) {
        vector<string> out;
        string cur, pal;
        istringstream is(s);
        while (is >> pal) {
            if (!cur.empty() && largoVisible(cur) + 1 + largoVisible(pal) > w) {
                out.push_back(cur);
                cur = "  " + pal;
            } else {
                cur += (cur.empty() ? "" : " ") + pal;
            }
        }
        if (!cur.empty()) out.push_back(cur);
        if (out.empty()) out.push_back("");
        return out;
    }

    // cajas 
    vector<string> cajaV(const string& titulo, const vector<string>& ls, int W, int minInner = 0) {
        int in = W - 2;
        vector<string> o;
        string t = titulo.empty() ? "" : " " + titulo + " ";
        string top = BORDE + "┌─" + RST + NEG + ROSA + t + RST + BORDE;
        for (int i = 0; i < in - 1 - largoVisible(t); i++) top += "─";
        top += "┐" + RST;
        o.push_back(top);
        size_t n = max(ls.size(), (size_t)minInner);
        for (size_t i = 0; i < n; i++) {
            string l = i < ls.size() ? ls[i] : "";
            o.push_back(BORDE + "│" + RST + " " + rellenar(l, in - 2) + " " + BORDE + "│" + RST);
        }
        o.push_back(BORDE + "└" + rep("─", in) + "┘" + RST);
        return o;
    }

    void caja(ostream& o, const string& titulo, const vector<string>& ls) {
        vector<string> v = cajaV(titulo, ls, ANCHO);
        for (size_t i = 0; i < v.size(); i++) o << v[i] << "\033[K\n";
    }

    // Pega dos columnas lado a lado.
    void unir(ostream& o, const vector<string>& a, int wa, const vector<string>& b, int wb) {
        size_t n = max(a.size(), b.size());
        for (size_t i = 0; i < n; i++) {
            string l = i < a.size() ? a[i] : string(wa, ' ');
            string r = i < b.size() ? b[i] : string(wb, ' ');
            o << l << " " << r << "\033[K\n";
        }
    }

    //color del bloque 
    bool resaltado(int inicio, const Resalte& r) {
        return r.elegido == inicio || r.buscando == inicio || r.mejor == inicio ||
            r.dividido == inicio || r.buddyNuevo == inicio;
    }

    int colorBloque(int inicio, int base, const Resalte& r) {
        if (r.elegido == inicio) return C_ELEGIDO;
        if (r.buscando == inicio) return C_BUSCA;
        if (r.mejor == inicio || r.dividido == inicio || r.buddyNuevo == inicio) return C_MEJOR;
        return base;
    }

    //bloques de memoria, procesos en espera, cola RR
    vector<string> tarjeta(const vector<string>& txt, int bg, int ancho, int frag = 0) {
        int in = ancho - 2;
        vector<string> o;
        o.push_back(color(bg, "┌" + rep("─", in) + "┐"));
        for (size_t i = 0; i < txt.size(); i++) {
            string inner = centrar(recortar(txt[i], in), in);
            if (frag > 0 && frag < in)
                o.push_back(color(bg, "│" + inner.substr(0, in - frag)) + color(C_FRAG, inner.substr(in - frag) + "│"));
            else
                o.push_back(color(bg, "│" + inner + "│"));
        }
        o.push_back(color(bg, "└" + rep("─", in) + "┘"));
        return o;
    }

    const int CW = 13;  // ancho de proceso en espera

    //pantalla de simulacion

    int filasTerminal() {
        struct winsize w;
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_row > 0) return w.ws_row;
        return 50;
    }

    int anchoTerminal() {
        struct winsize w;
        int c = 200;
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col > 0) c = w.ws_col;
        return max(COLS_MIN, min(260, c));
    }

    // Alto de la pantalla
    int altoPantalla() { 
        return max(FILAS_MIN, min(80, filasTerminal())); 
    }

    void unir3(ostream& o, const vector<string>& a, int wa, const vector<string>& b, int wb, const vector<string>& c, int wc) {
        size_t n = max(a.size(), max(b.size(), c.size()));
        for (size_t i = 0; i < n; i++) {
            o << (i < a.size() ? a[i] : string(wa, ' ')) << " "
            << (i < b.size() ? b[i] : string(wb, ' ')) << " "
            << (i < c.size() ? c[i] : string(wc, ' ')) << "\033[K\n";
        }
    }

    // Memoria VERTICAL de tamano fijo: V filas visibles + 1 linea de pie + 2 de leyenda.
    vector<string> memoriaVertical(const vector<Celda>& mem, const Resalte& r, bool buddy, int total, int W, int V) {
        int n = (int)mem.size();

        // ventana de bloques
        static int ventana = 0;
        int foco = -1;
        for (int i = 0; i < n; i++) if (resaltado(mem[i].inicio, r)) { foco = i; break; }
        if (n <= V) ventana = 0;
        else {
            if (foco >= 0 && (foco < ventana || foco >= ventana + V)) ventana = foco - V / 2;
            ventana = max(0, min(ventana, n - V));
        }
        int ini = ventana, fin = min(n, ini + V);

        vector<double> occ(V, 0.0);
        vector<int> pri(V, 0), pcol(V, 0);
        double span = (double)total / V;
        for (int i = 0; i < n; i++) {
            double a = mem[i].inicio, b = a + mem[i].tam;
            int r0 = min(V - 1, (int)(a / span)), r1 = min(V - 1, (int)((b - 1e-9) / span));
            int p = 0, col = 0;
            if (r.elegido == mem[i].inicio) { p = 3; col = C_ELEGIDO; }
            else if (r.buscando == mem[i].inicio) { p = 2; col = C_BUSCA; }
            else if (r.mejor == mem[i].inicio || r.dividido == mem[i].inicio || r.buddyNuevo == mem[i].inicio) { p = 1; col = C_MEJOR; }
            for (int k = r0; k <= r1; k++) {
                double ov = max(0.0, min(b, (k + 1) * span) - max(a, k * span));
                if (mem[i].id) occ[k] += ov;
                if (p > pri[k]) { pri[k] = p; pcol[k] = col; }
            }
        }
        double vistoA = mem[ini].inicio, vistoB = mem[fin - 1].inicio + mem[fin - 1].tam;

        int LABW = 6;
        for (int i = ini; i < fin; i++) if (mem[i].id) LABW = max(LABW, (int)to_string(mem[i].id).size() + 1);
        int TW = LABW + 1 + 8;               
        int minBw = TW + 2;
        int WB = W - 3;                    
        double lt = log2((double)max(2, total));

        vector<string> out;
        for (int k = 0; k < V; k++) {
            double lo = k * span, hi = (k + 1) * span;
            int bgMapa = pri[k] ? pcol[k] : (occ[k] >= span / 2 ? C_OCUPADO : C_LIBRE);
            bool enVista = (hi > vistoA && lo < vistoB);
            string fila = color(bgMapa, " ") + (enVista ? color(C_MEJOR, " ") : string(" ")) + " ";
            int i = ini + k;
            if (i < fin) {
                const Celda& c = mem[i];
                int base = c.id ? C_OCUPADO : C_LIBRE;
                int bg = colorBloque(c.inicio, base, r);
                string label = c.id ? "P" + to_string(c.id) : "libre";
                string sz = to_string(c.tam) + " KB";
                string txt = " " + rellenar(label, LABW) + " " + string(max(0, 8 - (int)sz.size()), ' ') + sz + " ";
                int bw = WB < minBw ? WB : minBw + (int)((WB - minBw) * log2((double)max(1, c.tam)) / lt);
                bw = max(min(bw, WB), min(WB, (int)txt.size()));
                string barra = rellenar(txt, bw);
                int fc = 0;
                if (c.id && buddy && c.tamProc < c.tam && bg == base) {
                    int libreCols = bw - (int)txt.size();
                    if (libreCols >= 1)
                        fc = min(libreCols, max(1, (int)lround(bw * (double)(c.tam - c.tamProc) / c.tam)));
                }
                if (fc > 0) fila += color(bg, barra.substr(0, bw - fc)) + color(C_FRAG, barra.substr(bw - fc));
                else        fila += color(bg, barra);
            }
            out.push_back(fila);
        }
        out.push_back(color(C_MEJOR, " ") + " bloques " + to_string(ini + 1) + "-" + to_string(fin) + " de " + to_string(n));
        out.push_back(color(C_LIBRE, " ") + " libre  " + color(C_OCUPADO, " ") + " ocupado  " + color(C_FRAG, " ") + " frag. buddy");
        out.push_back(color(C_BUSCA, " ") + " revisando  " + color(C_MEJOR, " ") + " mejor/split  " + color(C_ELEGIDO, " ") + " elegido");
        return out;
    }

    void dibujar(const Config& cfg, const vector<Celda>& mem, const vector<Celda>& espera, const vector<Celda>& cola, const vector<Fila>& filas, int nProcesos) {
        const Resalte& r = vista().resalte;
        const int Wtot = anchoTerminal();
        const int H = altoPantalla();
        const int RW = 50;                  // columna derecha de las bandas de arriba y abajo
        const int LW = Wtot - RW - 1;       // columna izquierda
        const int WL = LW - 4;

        int total = cfg.mem * 1024, usada = 0, frag = 0;
        for (size_t i = 0; i < mem.size(); i++)
            if (mem[i].id) { usada += mem[i].tam; frag += mem[i].tam - mem[i].tamProc; }
        int pct = total ? (int)lround(100.0 * usada / total) : 0;
        int llenos = pct * 24 / 100;
        bool buddy = !cfg.bestFit;

        //banda superior
        vector<string> infoBox = cajaV("Algoritmo", {
            string(NEG) + (cfg.bestFit ? "Mejor Ajuste" : "Buddy System") + RST,
            "Quantum: " + to_string(cfg.quantum) + "   Memoria: " + to_string(cfg.mem) + " MB   Procesos: " + to_string(nProcesos),
            color(C_OCUPADO, string(llenos, ' ')) + color(C_LIBRE, string(24 - llenos, ' ')) + " " + to_string(pct) + "%",
            "usado " + to_string(usada) + " / " + to_string(total) + " KB",
            buddy ? "frag. interna: " + to_string(frag) + " KB" : ""}, RW);

        vector<string> tituloBox = cajaV("", {centrar(ROSA + NEG + "⋈  S I M U L A C I Ó N   D E   P L A N I F I C A C I Ó N  ⋈" + RST, WL)}, LW);

        vector<string> esLines;
        if (espera.empty()) {
            esLines.push_back("ninguno");
        } else {
            string cur; int len = 0;
            for (size_t i = 0; i < espera.size(); i++) {
                string ch = color(C_OCUPADO, " P" + to_string(espera[i].id) + " " + to_string(espera[i].tamProc) +
                                            " KB t=" + to_string(espera[i].tRes) + " ");
                int l = largoVisible(ch);
                if (len > 0 && len + l + 1 > WL) { esLines.push_back(cur); cur.clear(); len = 0; }
                cur += ch + " ";
                len += l + 1;
            }
            esLines.push_back(cur);
        }
        int topH = max((int)tituloBox.size() + (int)esLines.size() + 2, (int)infoBox.size());
        int esMin = topH - (int)tituloBox.size() - 2;
        vector<string> esBox = cajaV("Proceso en espera (" + to_string(espera.size()) + ")", esLines, LW, esMin);
        vector<string> L, R;
        L.insert(L.end(), tituloBox.begin(), tituloBox.end());
        L.insert(L.end(), esBox.begin(), esBox.end());
        if ((int)infoBox.size() < topH) infoBox = cajaV("Algoritmo", {
            string(NEG) + (cfg.bestFit ? "Mejor Ajuste" : "Buddy System") + RST,
            "Quantum: " + to_string(cfg.quantum) + "   Memoria: " + to_string(cfg.mem) + " MB   Procesos: " + to_string(nProcesos),
            color(C_OCUPADO, string(llenos, ' ')) + color(C_LIBRE, string(24 - llenos, ' ')) + " " + to_string(pct) + "%",
            "usado " + to_string(usada) + " / " + to_string(total) + " KB",
            buddy ? "frag. interna: " + to_string(frag) + " KB" : ""}, RW, topH - 2);
        R = infoBox;

        // banda inferior
        const int innerBottom = 4;
        vector<string> rl;
        string sig, resto;
        if (cola.empty()) {
            rl.push_back(centrar("lista vacía", WL));
        } else {
            vector<string> items;
            vector<int> lens;
            for (size_t k = 0; k < cola.size(); k++) {
                string ch = color(k == 0 ? C_BUSCA : C_FRAG, " P" + to_string(cola[k].id) + " t=" + to_string(cola[k].tRes) + " ") + " ->";
                items.push_back(ch);
                lens.push_back(largoVisible(ch));
            }
            size_t k = 0;
            while (k < items.size() && (int)rl.size() < innerBottom - 1) {
                size_t j = k;
                int len = 0;
                while (j < items.size() && (j == k || len + 1 + lens[j] <= WL)) {
                    len += (j == k ? 0 : 1) + lens[j];
                    j++;
                }
                string line;
                for (size_t q = j; q-- > k;) {                 
                    line += items[q];
                    if (q > k) line += " ";
                }
                rl.push_back(string(max(0, WL - len), ' ') + line);
                k = j;
            }
            if (k < items.size()) resto = "(+" + to_string(items.size() - k) + " procesos mas en la cola)";
            sig = "siguiente proceso: P" + to_string(cola[0].id);
        }
        while ((int)rl.size() < innerBottom - 1) rl.push_back("");
        {
            string izq = "[ENTER] Salir";
            int hueco = max(1, WL - (int)izq.size() - (int)resto.size() - (int)sig.size());
            int h1 = hueco / 2, h2 = hueco - h1;
            rl.push_back(NEG + izq + RST + string(h1, ' ') + resto + string(h2, ' ') + NEG + sig + RST);
        }
        vector<string> rrBox = cajaV("Lista RR (" + to_string(cola.size()) + ")", rl, LW, innerBottom);

        vector<string> cs;
        if (vista().cpuActivo) {
            const Celda& c = vista().cpu;
            cs.push_back(centrar(color(C_ELEGIDO, "   P" + to_string(c.id) + "   "), RW - 4));
            cs.push_back(centrar("tiempo res: " + to_string(c.tRes), RW - 4));
            cs.push_back(centrar("tamaño: " + to_string(c.tamProc) + " KB", RW - 4));
        } else {
            cs.push_back("");
            cs.push_back(centrar("CPU libre", RW - 4));
        }
        vector<string> cpuBox = cajaV("CPU - proceso en ejecución", cs, RW, innerBottom);

        //banda central 
        int M = H - 1 - topH - (int)rrBox.size();      // alto de las tres cajas
        M = max(M, 12);
        const int WM = 50, WS = 44;
        const int WT = Wtot - WM - WS - 2;
        int V = M - 5;                                  // filas visibles de la memoria

        vector<string> memBox = cajaV("Memoria (" + to_string(total) + " KB)", memoriaVertical(mem, r, buddy, total, WM - 4, V), WM, M - 2);

        // tabla de procesos
        const int GW = 36;
        const int G = max(1, (WT - 4) / GW);
        int filasPorGrupo = M - 3;
        size_t mostrar = min(filas.size(), (size_t)G * filasPorGrupo);
        auto fmt = [this](const string& a, const string& b, const string& c, const string& d, const string& e) {
            return rellenar(a, 5) + rellenar(b, 9) + rellenar(c, 6) + rellenar(d, 6) + rellenar(e, 8);
        };
        vector<string> ts;
        {
            int usadas = (int)min(mostrar, (size_t)filasPorGrupo);
            string hdr;
            for (int g = 0; g < G; g++) {
                if ((size_t)g * filasPorGrupo < mostrar) hdr += color(C_LIBRE, fmt("ID", "Tamaño", "T.ej", "T.res", "Estado")) + "  ";
                else hdr += string(GW, ' ');
            }
            ts.push_back(hdr);
            for (int rr = 0; rr < usadas; rr++) {
                string row;
                for (int g = 0; g < G; g++) {
                    size_t idx = (size_t)g * filasPorGrupo + rr;
                    if (idx < mostrar) {
                        const Fila& f = filas[idx];
                        row += fmt("P" + to_string(f.id), to_string(f.tam) + " KB", to_string(f.total),
                                to_string(f.rest), f.estado) + "  ";
                    } else row += string(GW, ' ');
                }
                ts.push_back(row);
            }
        }
        string titTabla = "Procesos activos (" + to_string(filas.size()) + ")";
        if (mostrar < filas.size()) titTabla += " - mostrando " + to_string(mostrar);
        vector<string> tablaBox = cajaV(titTabla, ts, WT, M - 2);

        // mensajes
        vector<string> ms;
        {
            const deque<string>& bit = vista().bitacora;
            size_t cap = (size_t)(M - 2);
            size_t desde = bit.size() > cap ? bit.size() - cap : 0;
            for (size_t i = desde; i < bit.size(); i++) {
                string t = recortar(bit[i], WS - 4);
                ms.push_back(i + 1 == bit.size() ? NEG + t + RST : t);
            }
        }
        vector<string> msgBox = cajaV("Mensajes", ms, WS, M - 2);

        ostringstream o;
        o << "\033[H";
        unir(o, L, LW, R, RW);                               // banda superior
        unir3(o, memBox, WM, tablaBox, WT, msgBox, WS);      // banda media
        unir(o, rrBox, LW, cpuBox, RW);                      // banda inferior
        o << "\033[J";
        cout << o.str() << flush;
    }


    bool terminalChica() {
        struct winsize w;
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0) return w.ws_col < COLS_MIN || w.ws_row < FILAS_MIN;
        return false;
    }

    void portada() {
        limpiar();
        string bloques = color(C_LIBRE, "   libre   ") + color(C_OCUPADO, "    P1    ") + color(C_OCUPADO, "    P2    ") +
                        color(C_FRAG, "  frag  ") + color(C_LIBRE, "   libre   ") + color(C_OCUPADO, "    P3    ") +
                        color(C_BUSCA, "  cpu  ") + color(C_ELEGIDO, "  ok  ");
        caja(cout, "", {
            "",
            centrar(ROSA + NEG + "⋈  S I M U L A C I Ó N   D E   P L A N I F I C A C I Ó N  ⋈" + RST, ANCHO - 4),
            "",
            centrar("Round Robin  +  Mejor Ajuste / Buddy System", ANCHO - 4),
            "",
            centrar(bloques, ANCHO - 4),
            ""});
        for (int i = 0; i <= 30; i++) {
            cout << "\r  Cargando [" << ROSA << string(i, '#') << RST << string(30 - i, '.') << "]" << flush;
            this_thread::sleep_for(chrono::milliseconds(40));
        }
        cout << "\n\n  Presiona ENTER para comenzar...";
        string t;
        getline(cin, t);
    }

    int leerInt(const string& prompt, int lo, int hi) {
        string l;
        while (true) {
            cout << prompt << flush;
            if (!getline(cin, l)) exit(0);
            try {
                size_t p = 0;
                int v = stoi(l, &p);
                if (p == l.size() && v >= lo && v <= hi) return v;
            } catch (...) {}
            cout << "  " << ROSA << "Valor no valido: escribe un entero entre " << lo << " y " << hi << "." << RST << "\n";
        }
    }

    void pantallaConfig(const Config& c, int paso) {
        limpiar();
        string campos[5] = {"Tamaño de memoria", "Tamaño máximo de proceso", "Quantum máximo del proceso",
                            "Quantum del sistema", "Algoritmo de asignación"};
        string val[5] = {to_string(c.mem) + " MB", to_string(c.tamMax) + " KB", to_string(c.quantumMax),
                        to_string(c.quantum), c.bestFit ? "Mejor Ajuste" : "Buddy System"};
        vector<string> ls;
        for (int i = 0; i < 5; i++) {
            string marca = i < paso ? "[x]" : (i == paso ? " > " : "[ ]");
            ls.push_back(marca + " " + rellenar(campos[i], 30) + (i < paso ? NEG + val[i] + RST : ""));
        }
        caja(cout, "CONFIGURACIÓN", ls);
        cout << "\n";
    }

    Config pedirConfig() {
        Config c;
        pantallaConfig(c, 0);
        cout << "  1) 1 MB    2) 4 MB    3) 8 MB\n";
        int o = leerInt("  Opcion: ", 1, 3);
        c.mem = (o == 1) ? 1 : (o == 2) ? 4 : 8;

        pantallaConfig(c, 1);
        c.tamMax = leerInt("  Tamaño máximo de proceso en KB (1-" + to_string(c.mem * 1024) + "): ", 1, c.mem * 1024);

        pantallaConfig(c, 2);
        c.quantumMax = leerInt("  Quantum máximo del proceso, o sea su tiempo máximo de ejecución (1-1000): ", 1, 1000);

        pantallaConfig(c, 3);
        c.quantum = leerInt("  Quantum del sistema (1-" + to_string(c.quantumMax) + "): ", 1, c.quantumMax);

        pantallaConfig(c, 4);
        cout << "  1) Mejor Ajuste    2) Buddy System\n";
        c.bestFit = (leerInt("  Opcion: ", 1, 2) == 1);

        pantallaConfig(c, 5);
        if (terminalChica())
            cout << "  " << ROSA << "Agranda la terminal (minimo " << COLS_MIN << " columnas x " << FILAS_MIN
                    << " filas) para ver bien la simulacion." << RST << "\n\n";
        cout << "  ENTER para iniciar la simulacion...";
        string t;
        getline(cin, t);
        return c;
    }
};