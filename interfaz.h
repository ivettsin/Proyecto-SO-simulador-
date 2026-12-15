#pragma once
#include <iostream>
#include <sstream>
#include <vector>
#include <deque>
#include <string>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <climits>
#include <thread>
#include <chrono>
#include <sys/ioctl.h>
#include <unistd.h>
#include "vista.h"

using namespace std;

class interfaz {
public:
    static const string& RST() { static const string v = "\033[0m"; return v; }
    static const string& NEG() { static const string v = "\033[1m"; return v; }

    static const int ANCHO = 104;
    static const int ALTO_PANTALLA = 18;
    static const int LW = 78;
    static const int RW = 40;
    static const int COLS_MIN = 110;
    static const int FILAS_MIN = 36;

    static const int C_LIBRE   = 218;
    static const int C_OCUPADO = 153;
    static const int C_COLA    = 183;
    static const int C_BUSCA   = 227;
    static const int C_MEJOR   = 141;
    static const int C_ELEGIDO = 120;
    static const string& ROSA() { static const string v = "\033[38;5;205m"; return v; }
    static const string& BORDE() { static const string v = "\033[38;5;141m"; return v; }

    static const int ALTO_GRAFICA = 28;

    struct Config {
        int memMB = 0;
        int tamMax = 0;
        int quantumMax = 0;
        int quantum = 0;
        bool bestFit = true;
        int velocidadMs = 500;
    };

    struct Fila {
        int id, tam, total, rest;
        string estado;
    };

    static int largoVisible(const string& s) {
        int n = 0;
        for (size_t i = 0; i < s.size();) {
            if (s[i] == '\033') { while (i < s.size() && s[i] != 'm') i++; i++; }
            else { if ((s[i] & 0xC0) != 0x80) n++; i++; }
        }
        return n;
    }
    static string rellenar(const string& s, int w) {
        return s + string(max(0, w - largoVisible(s)), ' ');
    }
    static string centrar(const string& s, int w) {
        int l = largoVisible(s), izq = max(0, (w - l) / 2);
        return string(izq, ' ') + s + string(max(0, w - l - izq), ' ');
    }
    static string recortar(const string& s, int w) {
        string o; int n = 0;
        for (size_t i = 0; i < s.size() && n < w; n++) {
            unsigned char c = s[i];
            int len = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
            o += s.substr(i, len); i += len;
        }
        return o;
    }
    static string rep(const string& s, int n) {
        string r;
        for (int i = 0; i < n; i++) r += s;
        return r;
    }
    static string color(int bg, const string& t) {
        return "\033[48;5;" + to_string(bg) + "m\033[38;5;0m" + t + RST();
    }
    static void limpiar() { cout << "\033[2J\033[3J\033[H"; }

    static vector<string> envolver(const string& s, int w) {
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

    static vector<string> cajaV(const string& titulo, const vector<string>& ls, int W, int minInner = 0) {
        int in = W - 2;
        vector<string> o;
        string t = titulo.empty() ? "" : " " + titulo + " ";
        string top = BORDE() + "┌─" + RST() + NEG() + ROSA() + t + RST() + BORDE();
        for (int i = 0; i < in - 1 - largoVisible(t); i++) top += "─";
        top += "┐" + RST();
        o.push_back(top);
        size_t n = max(ls.size(), (size_t)minInner);
        for (size_t i = 0; i < n; i++) {
            string l = i < ls.size() ? ls[i] : "";
            o.push_back(BORDE() + "│" + RST() + " " + rellenar(l, in - 2) + " " + BORDE() + "│" + RST());
        }
        o.push_back(BORDE() + "└" + rep("─", in) + "┘" + RST());
        return o;
    }

    static void caja(ostream& o, const string& titulo, const vector<string>& ls, int minInner = 0) {
        vector<string> v = cajaV(titulo, ls, ANCHO, minInner);
        for (size_t i = 0; i < v.size(); i++) o << v[i] << "\033[K\n";
    }

    static void unir(ostream& o, const vector<string>& a, int wa, const vector<string>& b, int wb) {
        size_t n = max(a.size(), b.size());
        for (size_t i = 0; i < n; i++) {
            string l = i < a.size() ? a[i] : string(wa, ' ');
            string r = i < b.size() ? b[i] : string(wb, ' ');
            o << l << " " << r << "\033[K\n";
        }
    }

    static bool resaltado(int inicio, const Resalte& r) {
        return r.elegido == inicio || r.buscando == inicio || r.mejor == inicio ||
            r.dividido == inicio || r.buddyNuevo == inicio;
    }
    static int colorBloque(int inicio, int base, const Resalte& r) {
        if (r.elegido == inicio) return C_ELEGIDO;
        if (r.buscando == inicio) return C_BUSCA;
        if (r.mejor == inicio || r.dividido == inicio || r.buddyNuevo == inicio) return C_MEJOR;
        return base;
    }

    static int filasTerminal() {
        struct winsize w;
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_row > 0) return w.ws_row;
        return 50;
    }

    static int anchoTerminal() {
        struct winsize w;
        int c = 140;
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col > 0) c = w.ws_col;
        return max(COLS_MIN, min(260, c));
    }

    static vector<string> memoriaBloques(const vector<Celda>& mem, const Resalte& r, bool buddy, int W, int total) {
        vector<string> out;
        if (W <= 0 || total <= 0) return {""};

        const int ejeW = 8;
        const int areaW = max(10, W - ejeW);

        if (mem.empty()) {
            for (int row = 0; row < ALTO_GRAFICA; ++row) {
                out.push_back(rellenar("       │", ejeW) + string(areaW, ' '));
            }
            out.push_back(string(ejeW - 1, ' ') + "└" + rep("─", areaW));
            out.push_back(string(ejeW, ' ') + centrar("sin bloques", areaW));
            out.push_back(string(ejeW, ' ') + string(areaW, ' '));
            return out;
        }

        const int n = (int)mem.size();
        const int gap = 1;
        int colW = max(3, (areaW - gap * (n - 1)) / max(1, n));
        int maxColsVisibles = max(1, (areaW + gap) / (colW + gap));
        int vis = min(n, maxColsVisibles);

        vector<int> barH(vis, 0);
        vector<int> barBg(vis, C_LIBRE);
        vector<string> barId(vis, "");
        vector<string> barTam(vis, "");

        for (int i = 0; i < vis; ++i) {
            const Celda& c = mem[i];
            int base = c.id ? C_OCUPADO : C_LIBRE;
            barBg[i] = colorBloque(c.inicio, base, r);

            int tamEf = max(1, c.tam);
            double frac = max(0.0, min(1.0, (double)tamEf / (double)total));
            int h = (int)lround(frac * ALTO_GRAFICA);
            if (c.tam > 0 && h < 1) h = 1;
            barH[i] = min(ALTO_GRAFICA, h);

            barId[i] = c.id ? ("P" + to_string(c.id)) : "L";
            barTam[i] = to_string(c.tam) + "K";
        }

        for (int row = ALTO_GRAFICA; row >= 1; --row) {
            int nivelKB = (int)lround((double)row * total / ALTO_GRAFICA);
            string etiquetaY;
            if (row == ALTO_GRAFICA || row == (ALTO_GRAFICA * 3) / 4 ||
                row == ALTO_GRAFICA / 2 || row == ALTO_GRAFICA / 4 || row == 1) {
                etiquetaY = to_string(nivelKB) + "K";
            }
            string linea = rellenar(etiquetaY, ejeW - 2) + " │";

            for (int i = 0; i < vis; ++i) {
                if (barH[i] >= row) {
                    linea += color(barBg[i], string(colW, ' '));
                } else {
                    linea += string(colW, ' ');
                }
                if (i + 1 < vis) linea += string(gap, ' ');
            }
            out.push_back(rellenar(linea, W));
        }

        int totalDibujadoW = vis * colW + (vis > 1 ? (vis - 1) * gap : 0);
        string ejeX = string(ejeW - 2, ' ') + " └" + rep("─", min(areaW, totalDibujadoW));
        out.push_back(rellenar(ejeX, W));

        string filaIds = string(ejeW, ' ');
        for (int i = 0; i < vis; ++i) {
            filaIds += centrar(recortar(barId[i], colW), colW);
            if (i + 1 < vis) filaIds += string(gap, ' ');
        }
        out.push_back(rellenar(filaIds, W));

        string filaTams = string(ejeW, ' ');
        for (int i = 0; i < vis; ++i) {
            filaTams += centrar(recortar(barTam[i], colW), colW);
            if (i + 1 < vis) filaTams += string(gap, ' ');
        }
        out.push_back(rellenar(filaTams, W));

        if (vis < n) {
            out.push_back(rellenar(string(ejeW, ' ') + "(mostrando " + to_string(vis) + " de " + to_string(n) + " bloques)", W));
        }

        return out;
    }

    static void dibujar(const Config& cfg, const vector<Celda>& mem, const vector<Celda>& espera,
                        const vector<Celda>& cola, const vector<Fila>& filas, int nProcesos) {
        const Resalte& r = vista().resalte;
        const int Wtot = anchoTerminal();
        const int RW = min(44, max(32, Wtot / 3));
        const int LW = Wtot - RW - 1;
        const int WL = LW - 4;

        int total = cfg.memMB * 1024, usada = 0;
        for (size_t i = 0; i < mem.size(); i++)
            if (mem[i].id) usada += mem[i].tam;
        int pct = total ? (int)lround(100.0 * usada / total) : 0;
        int barLen = max(10, min(24, RW - 12));
        int llenos = pct * barLen / 100;
        bool buddy = !cfg.bestFit;

        vector<string> infoBox = cajaV("Algoritmo", {
            string(NEG()) + (cfg.bestFit ? "Mejor Ajuste" : "Buddy System") + RST(),
            "Quantum: " + to_string(cfg.quantum) + "   Memoria: " + to_string(cfg.memMB) + " MB",
            "Procesos creados: " + to_string(nProcesos),
            color(C_OCUPADO, string(llenos, ' ')) + color(C_LIBRE, string(barLen - llenos, ' ')) + " " + to_string(pct) + "%",
            "usado " + to_string(usada) + " / " + to_string(total) + " KB"}, RW);

        vector<string> tituloBox = cajaV("", {centrar(ROSA() + NEG() + "⋈  S I M U L A C I Ó N   D E   P L A N I F I C A C I Ó N  ⋈" + RST(), WL)}, LW);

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

        vector<string> ml = memoriaBloques(mem, r, buddy, WL, total);
        ml.push_back("");
        {
            string holgada = color(C_LIBRE, " ") + " libre   " + color(C_OCUPADO, " ") + " ocupado   " +
                            color(C_BUSCA, " ") + " revisando   " + color(C_MEJOR, " ") + " mejor/split   " +
                            color(C_ELEGIDO, " ") + " elegido";
            string compacta = color(C_LIBRE, " ") + " libre  " + color(C_OCUPADO, " ") + " ocupado  " +
                            color(C_BUSCA, " ") + " revisa  " + color(C_MEJOR, " ") + " mejor/split  " +
                            color(C_ELEGIDO, " ") + " elegido";
            ml.push_back(largoVisible(holgada) <= WL ? holgada : compacta);
        }

        vector<string> esBox = cajaV("Proceso en espera (" + to_string(espera.size()) + ")", esLines, LW);
        vector<string> memBox = cajaV("Memoria (" + to_string(total) + " KB)", ml, LW);

        vector<string> L, R;
        L.insert(L.end(), tituloBox.begin(), tituloBox.end());
        L.insert(L.end(), esBox.begin(), esBox.end());
        L.insert(L.end(), memBox.begin(), memBox.end());

        int altoL = (int)L.size();
        int msgInnerH = max(1, altoL - (int)infoBox.size() - 2);
        vector<string> ms;
        {
            const deque<string>& bit = vista().bitacora;
            vector<string> candidatas;
            for (size_t i = 0; i < bit.size(); i++) {
                vector<string> env = envolver(bit[i], RW - 4);
                for (size_t j = 0; j < env.size(); j++) {
                    string t = recortar(env[j], RW - 4);
                    candidatas.push_back((i + 1 == bit.size()) ? (NEG() + t + RST()) : t);
                }
            }
            size_t desde = candidatas.size() > (size_t)msgInnerH ? candidatas.size() - (size_t)msgInnerH : 0;
            for (size_t i = desde; i < candidatas.size(); i++) {
                ms.push_back(candidatas[i]);
            }
        }

        R.insert(R.end(), infoBox.begin(), infoBox.end());
        vector<string> msgBox = cajaV("Mensajes", ms, RW, msgInnerH);
        R.insert(R.end(), msgBox.begin(), msgBox.end());

        vector<string> rl;
        string sig;
        if (cola.empty()) {
            rl.push_back(centrar("lista vacía", WL));
        } else {
            vector<string> items;
            vector<int> lens;
            for (size_t k = 0; k < cola.size(); ++k) {
                string ch = color(k == 0 ? C_BUSCA : C_COLA,
                                " P" + to_string(cola[k].id) + " t=" + to_string(cola[k].tRes) + " ");
                items.push_back(ch);
                lens.push_back(largoVisible(ch));
            }
            size_t k = 0;
            while (k < items.size()) {
                size_t j = k;
                int len = 0;
                while (j < items.size() && (j == k || len + 1 + lens[j] <= WL - 4)) {
                    len += (j == k ? 0 : 1) + lens[j];
                    ++j;
                }
                string line;
                for (size_t q = j; q-- > k;) {
                    line += items[q];
                    if (q > k) line += " ";
                }
                if (k == 0) line += "  →";
                rl.push_back(string(max(0, WL - largoVisible(line)), ' ') + line);
                k = j;
            }
            sig = "siguiente proceso: P" + to_string(cola[0].id);
        }
        {
            string izq = "[ENTER] Salir";
            int hueco = max(1, WL - (int)izq.size() - (int)sig.size());
            rl.push_back(NEG() + izq + RST() + string(hueco, ' ') + NEG() + sig + RST());
        }
        int innerBottom = max(3, (int)rl.size());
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

        const int GW = 36;
        const int G = max(2, (Wtot - 4) / GW);
        int usadas = altoL + (int)rrBox.size();
        int capFilas = max(1, filasTerminal() - usadas - 4);
        size_t maxMostrar = (size_t)capFilas * G;
        size_t mostrar = min(filas.size(), maxMostrar);
        int porGrupo = max(1, (int)((mostrar + G - 1) / G));
        auto fmt = [](const string& a, const string& b, const string& c, const string& d, const string& e) {
            return rellenar(a, 5) + rellenar(b, 9) + rellenar(c, 6) + rellenar(d, 6) + rellenar(e, 8);
        };
        vector<string> ts;
        {
            string hdr;
            for (int g = 0; g < G; g++) {
                if ((size_t)g * porGrupo < mostrar)
                    hdr += color(C_LIBRE, fmt("ID", "Tamaño", "T.ej", "T.res", "Estado")) + "  ";
                else
                    hdr += string(GW, ' ');
            }
            ts.push_back(hdr);
            for (int rr = 0; rr < porGrupo; rr++) {
                string row;
                for (int g = 0; g < G; g++) {
                    size_t idx = (size_t)g * porGrupo + rr;
                    if (idx < mostrar) {
                        const Fila& f = filas[idx];
                        row += fmt("P" + to_string(f.id), to_string(f.tam) + " KB", to_string(f.total),
                                to_string(f.rest), f.estado) + "  ";
                    } else {
                        row += string(GW, ' ');
                    }
                }
                ts.push_back(row);
            }
        }
        string titTabla = "Procesos activos (" + to_string(filas.size()) + ")";
        if (mostrar < filas.size()) titTabla += "  -  mostrando " + to_string(mostrar) + ", agranda la terminal para ver todos";
        vector<string> tablaBox = cajaV(titTabla, ts, Wtot);

        ostringstream o;
        o << "\033[2J\033[3J\033[H";
        unir(o, L, LW, R, RW);
        unir(o, rrBox, LW, cpuBox, RW);
        for (size_t i = 0; i < tablaBox.size(); i++) o << tablaBox[i] << "\033[K\n";
        o << "\033[J";
        cout << o.str() << flush;
    }

    static bool terminalChica() {
        struct winsize w;
        if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0 && w.ws_col > 0 && w.ws_row > 0) {
            return w.ws_col < COLS_MIN || w.ws_row < FILAS_MIN;
        }
        return false;
    }

    static void portada() {
        limpiar();
        int inW = ANCHO - 4;
        string bloques = color(C_LIBRE, "   libre   ") + color(C_OCUPADO, "    P1    ") + color(C_OCUPADO, "    P2    ") +
                        color(C_LIBRE, "   libre   ") + color(C_OCUPADO, "    P3    ") +
                        color(C_BUSCA, "  cpu  ") + color(C_ELEGIDO, "  ok  ");

        vector<string> banner = {
        u8"╔════════════════════════════════════════════════════════════════════════╗",
        u8"║  ███████╗██╗███╗   ███╗██╗   ██╗██╗      █████╗ ██████╗  ██████╗ ██████╗  ║",
        u8"║  ██╔════╝██║████╗ ████║██║   ██║██║     ██╔══██╗██╔══██╗██╔═══██╗██╔══██╗ ║",
        u8"║  ███████╗██║██╔████╔██║██║   ██║██║     ███████║██║  ██║██║   ██║██████╔╝ ║",
        u8"║  ╚════██║██║██║╚██╔╝██║██║   ██║██║     ██╔══██║██║  ██║██║   ██║██╔══██╗ ║",
        u8"║  ███████║██║██║ ╚═╝ ██║╚██████╔╝███████╗██║  ██║██████╔╝╚██████╔╝██║  ██║ ║",
        u8"║  ╚══════╝╚═╝╚═╝     ╚═╝ ╚═════╝ ╚══════╝╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚═╝  ╚═╝ ║",
        u8"╚════════════════════════════════════════════════════════════════════════╝"
    };


        vector<string> ls;
        ls.push_back("");
        for (size_t i = 0; i < banner.size(); ++i) {
            ls.push_back(ROSA() + NEG() + centrar(banner[i], inW) + RST());
        }
        ls.push_back("");
        ls.push_back(centrar("Round Robin  +  Mejor Ajuste / Buddy System", inW));
        ls.push_back("");
        ls.push_back(centrar(bloques, inW));
        ls.push_back("");

        caja(cout, "INICIO", ls, ALTO_PANTALLA);
        for (int i = 0; i <= 30; i++) {
            cout << "\r  Cargando [" << ROSA() << string(i, '#') << RST() << string(30 - i, '.') << "]" << flush;
            this_thread::sleep_for(chrono::milliseconds(40));
        }
        cout << "\n\n  Presiona ENTER para comenzar...";
        string t;
        getline(cin, t);
    }

    static int leerInt(const string& prompt, int lo, int hi) {
        string l;
        while (true) {
            cout << prompt << flush;
            if (!getline(cin, l)) exit(0);
            try {
                size_t p = 0;
                long long v = stoll(l, &p);
                if (p == l.size() && v >= (long long)lo && v <= (long long)hi) return (int)v;
            } catch (...) {}
            cout << "  " << ROSA() << "Valor no valido: escribe un entero entre " << lo << " y " << hi << "." << RST() << "\n";
        }
    }

    static void pantallaConfig(const Config& c, int paso) {
        limpiar();
        string campos[6] = {"Tamaño de memoria", "Tamaño máximo de proceso", "Quantum máximo del proceso",
                            "Quantum del sistema", "Algoritmo de asignación", "Velocidad del simulador"};
        string val[6] = {to_string(c.memMB) + " MB", to_string(c.tamMax) + " KB", to_string(c.quantumMax),
                        to_string(c.quantum), c.bestFit ? "Mejor Ajuste" : "Buddy System",
                        to_string(c.velocidadMs) + " ms"};
        vector<string> ls;
        ls.push_back("");
        for (int i = 0; i < 6; i++) {
            string marca = i < paso ? "[x]" : (i == paso ? " > " : "[ ]");
            ls.push_back("  " + marca + " " + rellenar(campos[i], 30) + (i < paso ? NEG() + val[i] + RST() : ""));
        }
        caja(cout, "CONFIGURACIÓN", ls, ALTO_PANTALLA);
        cout << "\n";
    }

    static Config pedirConfig() {
        Config c;
        pantallaConfig(c, 0);
        cout << "  1) 1 MB    2) 4 MB    3) 8 MB\n";
        int opcionMem = leerInt("  Opcion de memoria: ", 1, 3);
        c.memMB = (opcionMem == 1 ? 1 : opcionMem == 2 ? 4 : 8);

        pantallaConfig(c, 1);
        c.tamMax = leerInt("  Tamaño máximo de proceso en KB (1-" + to_string(c.memMB * 1024) + "): ", 1, c.memMB * 1024);

        pantallaConfig(c, 2);
        c.quantumMax = leerInt("  Quantum máximo del proceso (sin limite superior, >= 1): ", 1, INT_MAX);

        pantallaConfig(c, 3);
        c.quantum = leerInt("  Quantum del sistema (1-" + to_string(c.quantumMax) + "): ", 1, c.quantumMax);

        pantallaConfig(c, 4);
        cout << "  1) Mejor Ajuste    2) Buddy System\n";
        c.bestFit = (leerInt("  Opcion: ", 1, 2) == 1);

        pantallaConfig(c, 5);
        c.velocidadMs = leerInt("  Velocidad del simulador en ms (100-10000): ", 100, 10000);

        while (terminalChica()) {
            pantallaConfig(c, 6);
            struct winsize w {};
            int colsAct = 0, filasAct = 0;
            if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0) {
                colsAct = w.ws_col;
                filasAct = w.ws_row;
            }
            cout << "  " << ROSA()
                    << "No se puede iniciar aun: agranda la terminal a minimo "
                    << COLS_MIN << " columnas x " << FILAS_MIN << " filas"
                    << " (actual: " << colsAct << "x" << filasAct << ")."
                    << RST() << "\n";
            cout << "  Presiona ENTER para reintentar una vez ajustada la ventana...";
            string reintento;
            if (!getline(cin, reintento)) exit(0);
        }

        pantallaConfig(c, 6);
        cout << "  ENTER para iniciar la simulacion...";
        string t;
        getline(cin, t);
        return c;
    }
};