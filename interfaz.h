#pragma once
// interfaz de texto (ANSI) para la simulacion de planificacion.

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
#include <csignal>
#include <cstring>
#include <atomic>
#include <mutex>

#include "plataforma.h"
#include "vista.h"

using namespace std;

class interfaz {
public:

    static const string& RST() {
        static const string v = "\033[0m";
        return v;
    }

    static const string& NEG() {
        static const string v = "\033[1m";
        return v;
    }

    static const string& ROSA() {
        static const string v = "\033[38;5;205m";
        return v;
    }

    static const string& BORDE() {
        static const string v = "\033[38;5;141m";
        return v;
    }

    static constexpr int LW = 78;
    static constexpr int RW = 40;
    static constexpr int COLS_MIN = 110;
    static constexpr int FILAS_MIN = 36;

    static constexpr int C_LIBRE = 218;
    static constexpr int C_OCUPADO = 153;
    static constexpr int C_COLA = 183;
    static constexpr int C_BUSCA = 227;
    static constexpr int C_MEJOR = 141;
    static constexpr int C_ELEGIDO = 120;

    static constexpr int ALTO_GRAFICA = 40;
    static constexpr int FILAS_MAX_UN_PANEL = 210;
    static constexpr int FILAS_MAX_MULTI = 60;
    static constexpr int KB_POR_FILA_MIN = 5;

    struct Config {
        int memMB = 0;
        int tamMax = 0;
        int quantumMax = 0;
        int quantum = 0;
        bool bestFit = true;
        int velocidadMs = 500;
    };

    struct Fila {
        int id = 0;
        int tam = 0;
        int tamBloque = 0;
        int total = 0;
        int rest = 0;
        string estado;
    };

    // utilidades de texto
    static int largoVisible(const string& s) {
        int n = 0;

        for (size_t i = 0; i < s.size();) {
            if (s[i] == '\033') {
                while (i < s.size() && s[i] != 'm') {
                    i++;
                }
                if (i < s.size()) 
                    i++;
            }
            else {
                if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80)
                    n++;
                i++;
            }
        }

        return n;
    }

    static string rellenar(const string& s, int w) {
        return s + string(max(0, w - largoVisible(s)), ' ');
    }

    static string centrar(const string& s, int w) {
        int l = largoVisible(s);
        int izq = max(0, (w - l) / 2);
        return string(izq, ' ') + s +string(max(0, w - l - izq), ' ');
    }

    static string recortar(const string& s, int w) {
        string o;
        int n = 0;
        for (size_t i = 0; i < s.size() && n < w; n++) {
            unsigned char c = s[i];
            int len = c < 0x80 ? 1 :c >= 0xF0 ? 4 :c >= 0xE0 ? 3 : 2;
            o += s.substr(i, len);
            i += len;
        }

        return o;
    }

    static string rep(const string& s, int n) {
        string r;
        for (int i = 0; i < n; i++){
            r += s;
        }

        return r;
    }

    static string color(int bg, const string& t) {
        return "\033[48;5;" + to_string(bg) + "m\033[38;5;0m" + t + RST();
    }

    static void limpiar() {
        cout << "\033[2J\033[3J\033[H";
    }

    static vector<string> envolver(const string& s, int w) {
        vector<string> out;
        string cur, pal;

        istringstream is(s);

        while (is >> pal) {
            if (!cur.empty() && largoVisible(cur) + 1 + largoVisible(pal) > w) {
                out.push_back(cur);
                cur = "  " + pal;
            }
            else {
                cur += (cur.empty() ? "" : " ") + pal;
            }
        }

        if (!cur.empty())
            out.push_back(cur);

        if (out.empty())
            out.push_back("");

        return out;
    }

    // pantalla de simulacion

    static int filasTerminal() {
        int f = 0, c = 0;
        return plat::tamano(f, c) ? f : 50;
    }

    static int anchoTerminal() {
        int f = 0, c = 140;

        if (!plat::tamano(f, c))
            c = 140;
        return max(COLS_MIN, min(260, c));
    }

    static int altoPantalla() {
        return max(18, filasTerminal() - 9);
    }

    static string fmt1(double v) {
        ostringstream o;

        o.setf(ios::fixed);
        o.precision(2);
        o << v;
        return o.str();
    }

    static string centroTxt(const string& t) {
        int pad = max(0, (anchoTerminal() - largoVisible(t)) / 2);
        return string(pad, ' ') + t;
    }

    // cajas

    static vector<string> cajaV( const string& titulo,const vector<string>& ls,int W,int minInner = 0) {
        int in = W - 2;
        vector<string> o;
        string t = titulo.empty() ? "" : " " + titulo + " ";
        string top = BORDE() + "┌─" + RST() +NEG() + ROSA() + t + RST() + BORDE();

        for (int i = 0; i < in - 1 - largoVisible(t); i++){
            top += "─";
        }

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

    static void caja(ostream& o,const string& titulo,const vector<string>& ls,int minInner = 0) {
        vector<string> v = cajaV(titulo, ls, anchoTerminal(), minInner);

        for (size_t i = 0; i < v.size(); i++){
            o << v[i] << "\033[K\n";
        }
    }

    static void unir(ostream& o,const vector<string>& a,int wa,const vector<string>& b,int wb) {
        size_t n = max(a.size(), b.size());
        for (size_t i = 0; i < n; i++) {
            string l = i < a.size() ? a[i] : string(wa, ' ');
            string r = i < b.size() ? b[i] : string(wb, ' ');

            o << l << " " << r << "\033[K\n";
        }
    }

    // colores
    static bool resaltado(int inicio, const Resalte& r) {
        return r.elegido == inicio || r.buscando == inicio || r.mejor == inicio ||  r.dividido == inicio ||
               r.buddyNuevo == inicio;
    }

    static int colorBloque(int inicio, int base, const Resalte& r) {
        if (r.elegido == inicio)
            return C_ELEGIDO;
        if (r.buscando == inicio)
            return C_BUSCA;
        if (r.mejor == inicio ||r.dividido == inicio ||r.buddyNuevo == inicio)
            return C_MEJOR;
        return base;
    }

    // scroll
    static mutex& mtxPantalla() {
        static mutex m;
        return m;
    }

    static vector<string>& frameActual() {
        static vector<string> f;
        return f;
    }

    static int& scrollOff() {
        static int s = 0;
        return s;
    }

    static bool& visorActivo() {
        static bool b = false;
        return b;
    }

    static void escribirFd(const char* s) {
        plat::escribir(s);
    }

    static void terminarVisor() {
        if (!visorActivo())
            return;
        visorActivo() = false;

        plat::entradaNormal("\033[?25h\033[?1049l");
    }

    static void alSalirSenal(int sig) {
        terminarVisor();
        signal(sig, SIG_DFL);
        raise(sig);
    }

    static void iniciarVisor() {
        scrollOff() = 0;
        frameActual().clear();

        plat::entradaCruda();

        visorActivo() = true;

        escribirFd("\033[?1049h\033[2J\033[?25l");

        signal(SIGINT, alSalirSenal);
        signal(SIGTERM, alSalirSenal);

        atexit(terminarVisor);
    }

    static void pintarVisor() {
        const vector<string>& f = frameActual();
        int rows = filasTerminal();
        int vis = max(1, rows - 1);
        int n = (int)f.size();
        int maxOff = max(0, n - vis);
        int& off = scrollOff();

        off = max(0, min(off, maxOff));

        ostringstream o;

        o << "\033[?2026h";

        for (int i = 0; i < vis; i++) {
            o << "\033[" << (i + 1) << ";1H";
            if (off + i < n)
                o << f[off + i];
            o << "\033[K";
        }

        string st =  " ↑/↓ o rueda: desplazar   PgUp/PgDn: página   Inicio/Fin   ENTER: salir   |   líneas " +
            to_string(n ? off + 1 : 0) + "-" + to_string(min(n, off + vis)) + " de " + to_string(n) + " ";

        o << "\033[" << rows << ";1H\033[7m"<< rellenar(recortar(st, anchoTerminal()), anchoTerminal())
          << "\033[0m\033[K";

        o << "\033[?2026l";

        cout << o.str() << flush;
    }

    static void moverScroll(int d) {
        lock_guard<mutex> lk(mtxPantalla());
        scrollOff() += d;
        pintarVisor();
    }

    static void irA(bool fin) {
        lock_guard<mutex> lk(mtxPantalla());
        scrollOff() = fin ? INT_MAX / 2 : 0;
        pintarVisor();
    }

    static void leerTeclas(atomic<bool>& salir) {
        vector<plat::Ev> ev;

        while (!salir) {
            ev.clear();

            if (!plat::leerEventos(ev, 200)) {
                salir = true;
                break;
            }

            long delta = 0;
            int absoluto = 0;

            const int pag = max(1, filasTerminal() - 2);

            for (size_t i = 0; i < ev.size() && !salir; ++i) {
                switch (ev[i]) {
                    case plat::Ev::Enter:
                        salir = true;
                        break;

                    case plat::Ev::Arriba:
                        delta -= 1;
                        break;

                    case plat::Ev::Abajo:
                        delta += 1;
                        break;

                    case plat::Ev::RuedaArriba:
                        delta -= 3;
                        break;

                    case plat::Ev::RuedaAbajo:
                        delta += 3;
                        break;

                    case plat::Ev::PgArriba:
                        delta -= pag;
                        break;

                    case plat::Ev::PgAbajo:
                        delta += pag;
                        break;

                    case plat::Ev::Inicio:
                        absoluto = 1;
                        delta = 0;
                        break;

                    case plat::Ev::Fin:
                        absoluto = 2;
                        delta = 0;
                        break;
                }
            }

            if (salir)
                break;

            if (absoluto || delta) {
                lock_guard<mutex> lk(mtxPantalla());

                if (absoluto == 1)
                    scrollOff() = 0;
                else if (absoluto == 2)
                    scrollOff() = INT_MAX / 4;

                scrollOff() += (int)delta;

                pintarVisor();
            }
        }
    }

    // grafica de barras

    static int escalaKB(int total, int filasMax) {
        int paso = (int)ceil(
            (double)total / ((double)KB_POR_FILA_MIN * filasMax)
        ) * KB_POR_FILA_MIN;

        return max(KB_POR_FILA_MIN, paso);
    }

    static vector<string> panelBarras(const vector<Celda>& mem,size_t ini,size_t fin,
        const Resalte& r,int W,int total,int H,int colW,int paso) {
        vector<string> out;

        const int ejeW = 8;
        const int areaW = max(10, W - ejeW);
        const int gap = 1;
        int vis = (int)(fin - ini);

        vector<int> barH(vis, 0);
        vector<int> barBg(vis, C_LIBRE);
        vector<string> barId(vis);
        vector<string> barTam(vis);

        for (int i = 0; i < vis; ++i) {
            const Celda& c = mem[ini + i];
            barBg[i] = colorBloque(c.inicio,c.id ? C_OCUPADO : C_LIBRE,r);

            int h = (int)ceil((double)max(1, c.tam) / paso);

            barH[i] = max(1, min(H, h));
            barId[i] = c.id ? ("P" + to_string(c.id)) : "L";
            barTam[i] = to_string(c.tam) + "K";
        }

        for (int row = H; row >= 1; --row) {
            int nivelKB = min(total, row * paso);

            string linea = rellenar(to_string(nivelKB) + "K", ejeW - 2) + " │";

            for (int i = 0; i < vis; ++i) {
                linea += barH[i] >= row? color(barBg[i], string(colW, ' ')): string(colW, ' ');

                if (i + 1 < vis)
                    linea += string(gap, ' ');
            }

            out.push_back(rellenar(linea, W));
        }

        int dibW = vis * colW + (vis > 1 ? (vis - 1) * gap : 0);

        out.push_back(
            rellenar(string(ejeW - 2, ' ') + " └" +rep("─", min(areaW, dibW)),W)
        );

        string filaIds = string(ejeW, ' ');
        string filaTams = string(ejeW, ' ');

        for (int i = 0; i < vis; ++i) {
            string idt =(int)barId[i].size() > colW && barId[i] != "L" ? barId[i].substr(1) : barId[i];
            string tmt = (int)barTam[i].size() > colW ? barTam[i].substr(0, barTam[i].size() - 1) : barTam[i];

            filaIds += centrar(recortar(idt, colW), colW);
            filaTams += centrar(recortar(tmt, colW), colW);

            if (i + 1 < vis) {
                filaIds += string(gap, ' ');
                filaTams += string(gap, ' ');
            }
        }

        out.push_back(rellenar(filaIds, W));
        out.push_back(rellenar(filaTams, W));

        return out;
    }

    static vector<string> memoriaBloques( const vector<Celda>& mem, const Resalte& r, bool /*buddy*/, int W, int total, int* pasoOut = nullptr) {
        vector<string> out;

        if (W <= 0 || total <= 0)
            return {""};
        const int ejeW = 8;
        const int areaW = max(10, W - ejeW);
        const int gap = 1;

        if (mem.empty()) {
            int paso = escalaKB(total, FILAS_MAX_UN_PANEL);
            if (pasoOut)
                *pasoOut = paso;
            for (int row = 0; row < 20; ++row){
                out.push_back(rellenar("       │", ejeW) + string(areaW, ' '));
            }

            out.push_back(string(ejeW - 1, ' ') + "└" + rep("─", areaW));
            out.push_back(string(ejeW, ' ') + centrar("sin bloques", areaW));
            out.push_back(string(ejeW, ' ') + string(areaW, ' '));

            return out;
        }

        const int n = (int)mem.size();
        const int colMin = 4;

        const int capacidad = max(1,(areaW + gap) / (colMin + gap));
        const int paneles = (n + capacidad - 1) / capacidad;
        const int porPanel = (n + paneles - 1) / paneles;
        const int colW = max(colMin,(areaW - gap * (porPanel - 1)) / max(1, porPanel));
        const int paso = escalaKB(total,paneles == 1 ? FILAS_MAX_UN_PANEL : FILAS_MAX_MULTI);
        const int H = (total + paso - 1) / paso;

        if (pasoOut)
            *pasoOut = paso;
        for (int pn = 0; pn < paneles; ++pn) {
            size_t ini = (size_t)pn * porPanel;
            size_t fin = min((size_t)n, ini + porPanel);
            if (ini >= fin)
                break;
            if (paneles > 1) {
                if (pn > 0)
                    out.push_back("");
                out.push_back(
                    rellenar( NEG() + string("Bloques ") + to_string(ini + 1) + " a " +
                        to_string(fin) + " de " + to_string(n) + RST(), W)
                );
            }

            vector<string> p = panelBarras(
                mem, ini, fin, r, W, total, H, colW, paso
            );

            out.insert(out.end(), p.begin(), p.end());
        }

        return out;
    }

    // dibujar simulacion
    static void dibujar(const Config& cfg,const vector<Celda>& mem,const vector<Celda>& espera,const vector<Celda>& cola,const vector<Fila>& filas,int nProcesos) {
        const Resalte& r = vista().resalte;

        const int Wtot = anchoTerminal();
        const int WF = Wtot - 4;
        const int TL = Wtot / 2;
        const int TR = Wtot - TL - 1;
        const int WIL = TL - 4;

        int total = cfg.memMB * 1024;
        int usada = 0;

        for (size_t i = 0; i < mem.size(); i++){
            if (mem[i].id)
                usada += mem[i].tam;
        }

        int pct = total ? (int)lround(100.0 * usada / total) : 0;
        int barLen = max(10, min(30, TL - 16));
        int llenos = pct * barLen / 100;
        bool buddy = !cfg.bestFit;

        vector<string> tituloBox = cajaV("",{ centrar(
                    ROSA() + NEG() +"⋈  S I M U L A C I Ó N   D E   P L A N I F I C A C I Ó N  ⋈" +
                    RST(),WF)
            },
            Wtot
        );

        vector<string> infoBox = cajaV(
            "Algoritmo",
            {
                string(NEG()) +
                    (cfg.bestFit ? "Mejor Ajuste" : "Buddy System") +
                    RST(),

                "Quantum: " + to_string(cfg.quantum) +
                    "   Memoria: " + to_string(cfg.memMB) + " MB",

                "Procesos creados: " + to_string(nProcesos),

                color(C_OCUPADO, string(llenos, ' ')) +
                    color(C_LIBRE, string(barLen - llenos, ' ')) +
                    " " + to_string(pct) + "%",

                "usado " + to_string(usada) +
                    " / " + to_string(total) + " KB",

                "Atendidos: " + to_string(vista().est.atendidos) +
                    "   Tiempo medio de atención: " +
                    (vista().est.atendidos
                        ? fmt1((double)vista().est.sumaRetorno /
                               vista().est.atendidos)
                        : string("-"))
            },
            TL
        );

        vector<string> esLines;

        if (espera.empty()) 
            esLines.push_back("ninguno");
        else {
            string cur;
            int len = 0;
            for (size_t i = 0; i < espera.size(); i++) {
                string ch = color(
                    C_OCUPADO,
                    " P" + to_string(espera[i].id) + " " +
                    to_string(espera[i].tamProc) +
                    " KB t=" + to_string(espera[i].tRes) + " "
                );

                int l = largoVisible(ch);

                if (len > 0 && len + l + 1 > WIL) {
                    esLines.push_back(cur);
                    cur.clear();
                    len = 0;
                }

                cur += ch + " ";
                len += l + 1;
            }

            esLines.push_back(cur);
        }

        vector<string> esBox = cajaV(
            "Proceso en espera (" + to_string(espera.size()) + ")",
            esLines,
            TL
        );

        vector<string> L;

        L.insert(L.end(), infoBox.begin(), infoBox.end());
        L.insert(L.end(), esBox.begin(), esBox.end());

        int msgInnerH = max(1, (int)L.size() - 2);

        vector<string> ms;

            const deque<string>& bit = vista().bitacora;
            vector<string> candidatas;

            for (size_t i = 0; i < bit.size(); i++) {
                vector<string> env = envolver(bit[i], TR - 4);

                for (size_t j = 0; j < env.size(); j++) {
                    string t = recortar(env[j], TR - 4);

                    candidatas.push_back(
                        (i + 1 == bit.size())
                        ? (NEG() + t + RST())
                        : t
                    );
                }
            }

            size_t desde = candidatas.size() > (size_t)msgInnerH ? candidatas.size() - (size_t)msgInnerH: 0;

            for (size_t i = desde; i < candidatas.size(); i++){
                ms.push_back(candidatas[i]);
            }

        vector<string> R = cajaV("Mensajes", ms, TR, msgInnerH);

        // memoria

        int pasoKB = KB_POR_FILA_MIN;
        vector<string> ml = memoriaBloques(
            mem, r, buddy, WF, total, &pasoKB
        );

        ml.push_back("");

        string holgada =
            color(C_LIBRE, " ") + " libre   " +
            color(C_OCUPADO, " ") + " ocupado   " +
            color(C_BUSCA, " ") + " revisando   " +
            color(C_MEJOR, " ") + " mejor/split   " +
            color(C_ELEGIDO, " ") + " elegido";

        string compacta =
            color(C_LIBRE, " ") + " libre  " +
            color(C_OCUPADO, " ") + " ocupado  " +
            color(C_BUSCA, " ") + " revisa  " +
            color(C_MEJOR, " ") + " mejor/split  " +
            color(C_ELEGIDO, " ") + " elegido";

        ml.push_back(
            largoVisible(holgada) <= WF ? holgada : compacta
        );

        vector<string> memBox = cajaV(
            "Memoria (" + to_string(total) +
            " KB)  ·  1 fila = " + to_string(pasoKB) + " KB", ml, Wtot
        );

        // lista rr y cpu
        const int RW2 = min(44, max(32, Wtot / 3));
        const int LW2 = Wtot - RW2 - 1;
        const int WL2 = LW2 - 4;

        vector<string> rl;
        string sig;

        if (cola.empty()) 
            rl.push_back(centrar("lista vacía", WL2));
        else {
            vector<string> items;
            vector<int> lens;

            for (size_t k = 0; k < cola.size(); ++k) {
                string ch = color( k == 0 ? C_BUSCA : C_COLA," P" + to_string(cola[k].id) + " t=" + to_string(cola[k].tRes) + " ");
                items.push_back(ch);
                lens.push_back(largoVisible(ch));
            }

            vector<string> lineas;
            size_t k = 0;

            while (k < items.size()) {
                size_t j = k;
                int len = 0;
                while ( j < items.size() && (j == k || len + 1 + lens[j] <= WL2 - 4)) {
                    len += (j == k ? 0 : 1) + lens[j];
                    ++j;
                }

                string line;

                for (size_t q = j; q-- > k;) {
                    line += items[q];
                    if (q > k)
                        line += " ";
                }

                if (k == 0)
                    line += "  →";
                lineas.push_back(string(max(0, WL2 - largoVisible(line)), ' ') + line);
                k = j;
            }

            reverse(lineas.begin(), lineas.end());

            rl = lineas;

            sig = "siguiente proceso: P" + to_string(cola[0].id);
        }

        while (rl.size() < 2){
            rl.insert(rl.begin(), "");
        }

            string izq = "[ENTER] Salir";
            int hueco = max(
                1,
                WL2 - (int)izq.size() - (int)sig.size()
            );

            rl.push_back(
                NEG() + izq + RST() +
                string(hueco, ' ') +
                NEG() + sig + RST()
            );

        int innerBottom = max(3, (int)rl.size());
        vector<string> rrBox = cajaV(
            "Lista RR (" + to_string(cola.size()) + ")",
            rl, LW2,innerBottom );

        vector<string> cs;

        if (vista().cpuActivo) {
            const Celda& c = vista().cpu;
            cs.push_back(
                centrar(color(C_ELEGIDO, "   P" + to_string(c.id) + "   "),RW2 - 4)
            );

            cs.push_back(
                centrar("tiempo res: " + to_string(c.tRes), RW2 - 4)
            );

            cs.push_back(
                centrar("tamaño: " + to_string(c.tamProc) + " KB", RW2 - 4)
            );
        }
        else {
            cs.push_back("");
            cs.push_back(centrar("CPU libre", RW2 - 4));
        }

        vector<string> cpuBox = cajaV(
            "CPU - proceso en ejecución",
            cs,
            RW2,
            innerBottom
        );

        // tabla de procesos

        const int GW = 45;
        const int G = max(2, (Wtot - 4) / GW);
        size_t mostrar = filas.size();
        int porGrupo = max( 1,(int)((mostrar + G - 1) / G));

        auto fmt = []( const string& a,const string& b,const string& c,const string& d,const string& e,const string& f) {
            return rellenar(a, 5) + rellenar(b, 9) + rellenar(c, 9) + rellenar(d, 6) + rellenar(e, 6) + rellenar(f, 8);
        };

        vector<string> ts;

        string hdr;

        for (int g = 0; g < G; g++) {
            if ((size_t)g * porGrupo < mostrar) 
                hdr += color(C_LIBRE, fmt("ID", "T.proc", "T.bloque", "T.ej", "T.res", "Estado")) + "  ";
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
                    row += fmt( "P" + to_string(f.id), to_string(f.tam) + " KB",
                        f.tamBloque > 0 ? to_string(f.tamBloque) + " KB" : string("-"),
                        to_string(f.total),
                        to_string(f.rest),
                        f.estado
                    ) + "  ";
                }
                else 
                    row += string(GW, ' ');
            }

            ts.push_back(row);
        }

        vector<string> tablaBox = cajaV(
            "Procesos activos (" + to_string(filas.size()) + ")",
            ts,
            Wtot
        );

        ostringstream o;

        for (size_t i = 0; i < tituloBox.size(); i++){
            o << tituloBox[i] << "\033[K\n";
        }

        unir(o, L, TL, R, TR);

        for (size_t i = 0; i < memBox.size(); i++){
            o << memBox[i] << "\033[K\n";
        }

        unir(o, rrBox, LW2, cpuBox, RW2);

        for (size_t i = 0; i < tablaBox.size(); i++){
            o << tablaBox[i] << "\033[K\n";
        }

        vector<string> lineas;


        istringstream is(o.str());
        string ln;

        while (getline(is, ln)){
            lineas.push_back(ln);
        }


        lock_guard<mutex> lk(mtxPantalla());
        frameActual() = lineas;
        pintarVisor();
    }

    // modulo estadisticas

    static int mostrarEstadisticas(const Config& cfg, const Estadisticas& e) {
        const int Wtot = anchoTerminal();
        const int WL = Wtot / 2;
        const int WR = Wtot - WL - 1;
        const int total = cfg.memMB * 1024;

        auto prom = [](double suma, long n) {
            return n > 0 ? fmt1(suma / n) : string("-");
        };

        auto fila = [](const string& k, const string& v) {
            return rellenar(k, 44) + NEG() + v + RST();
        };

        auto espaciar = [](const vector<string>& in) {
            vector<string> o;
            for (size_t i = 0; i < in.size(); i++) {
                o.push_back(in[i]);

                if (!in[i].empty())
                    o.push_back("");
            }

            return o;
        };

        vector<string> banner = {
            u8"███████╗███████╗████████╗ █████╗ ██████╗ ██╗███████╗████████╗██╗ ██████╗ █████╗ ███████╗",
            u8"██╔════╝██╔════╝╚══██╔══╝██╔══██╗██╔══██╗██║██╔════╝╚══██╔══╝██║██╔════╝██╔══██╗██╔════╝",
            u8"█████╗  ███████╗   ██║   ███████║██║  ██║██║███████╗   ██║   ██║██║     ███████║███████╗",
            u8"██╔══╝  ╚════██║   ██║   ██╔══██║██║  ██║██║╚════██║   ██║   ██║██║     ██╔══██║╚════██║",
            u8"███████╗███████║   ██║   ██║  ██║██████╔╝██║███████║   ██║   ██║╚██████╗██║  ██║███████║",
            u8"╚══════╝╚══════╝   ╚═╝   ╚═╝  ╚═╝╚═════╝ ╚═╝╚══════╝   ╚═╝   ╚═╝ ╚═════╝╚═╝  ╚═╝╚══════╝"
        };

        long enVuelo = e.creados - e.atendidos;

        vector<string> izq = {
            fila("Procesos generados:", to_string(e.creados)),
            fila("Procesos admitidos en memoria:", to_string(e.admitidos)),
            fila("Total de procesos atendidos:", to_string(e.atendidos)),
            fila("Sin terminar al detener:", to_string(enVuelo)),"",
            fila("Tiempo simulado total:", to_string(e.reloj) + " unidades"),
            fila("Tiempo medio de atención (retorno):",prom((double)e.sumaRetorno, e.atendidos) + " u"),
            fila("Tiempo medio de ejecución:", prom((double)e.sumaServicio, e.atendidos) + " u"),
            fila("Tiempo medio de espera en cola:", prom((double)(e.sumaRetorno - e.sumaServicio), e.atendidos) + " u"),
            fila("Tiempo medio de espera por memoria:",prom((double)e.sumaEsperaMem, e.admitidos) + " u"),
            fila("Procesos atendidos por unidad de tiempo:",e.reloj > 0
                    ? fmt1((double)e.atendidos / e.reloj): string("-"))
        };

        double fragProm = e.muestras ? e.sumaFragInterna / e.muestras: 0;

        vector<string> der = {
            fila("Ocupación de memoria promedio:",
                 prom(e.sumaOcupacion, e.muestras) + " %"),

            fila("Ocupación de memoria máxima:",
                 fmt1(e.maxOcupacion) + " %"),

            fila("Fragmentación interna promedio:",
                 fmt1(fragProm) + " KB (" +
                 fmt1(total ? 100.0 * fragProm / total : 0) +
                 " % de la memoria)"),"",

            fila("Máximo de procesos en la lista RR:",
                 to_string(e.maxCola)),

            fila("Máximo de procesos esperando memoria:",
                 to_string(e.maxEspera)),

            ""
        };

        const char* notas[] = {
            "Tiempo = unidades de CPU consumidas (1 unidad = 1 de tiempo de ejecución).",
            "Tiempo de retorno = desde que llega el proceso hasta que termina.",
            "Ocupación y fragmentación: promedio ponderado por tiempo de CPU; máximos: el mayor valor observado."
        };

        auto armar = [&](bool conBanner, bool espaciado, bool menuAmplio) {
            vector<string> cab;
            if (conBanner) {
                cab.push_back("");

                for (size_t i = 0; i < banner.size(); i++)
                    cab.push_back(
                        ROSA() + NEG() +
                        centrar(banner[i], Wtot - 4) +
                        RST()
                    );
                cab.push_back("");
            }

            cab.push_back(
                centrar(
                    ROSA() + NEG() +
                    string("M Ó D U L O   D E   E S T A D Í S T I C A S") +
                    RST(),
                    Wtot - 4
                )
            );

            cab.push_back(
                centrar(
                    string("Algoritmo: ") +
                    (cfg.bestFit ? "Mejor Ajuste" : "Buddy System") +
                    "   ·   Memoria: " + to_string(cfg.memMB) +
                    " MB   ·   Quantum: " + to_string(cfg.quantum) +
                    "   ·   Quantum máx. proceso: " +
                    to_string(cfg.quantumMax) +
                    "   ·   Tam. máx. proceso: " +
                    to_string(cfg.tamMax) + " KB",
                    Wtot - 4
                )
            );

            if (conBanner)
                cab.push_back("");

            vector<string> cabBox = cajaV("", cab, Wtot);

            vector<string> izq2 = espaciado ? espaciar(izq) : izq;
            vector<string> der2 = espaciado ? espaciar(der) : der;

            for (int k = 0; k < 3; k++) {
                vector<string> w = envolver(notas[k], WR - 4);
                der2.insert(der2.end(), w.begin(), w.end());

                if (espaciado)
                    der2.push_back("");
            }

            int inner = (int)max(izq2.size(), der2.size());

            vector<string> izqBox = cajaV(
                "Procesos y tiempos",
                izq2,
                WL,
                inner
            );

            vector<string> derBox = cajaV(
                "Memoria y colas",
                der2,
                WR,
                inner
            );

            vector<string> menu;

            if (menuAmplio)
                menu.push_back("");

            menu.push_back(
                centrar(NEG() + string("¿Qué deseas hacer ahora?") + RST(), Wtot - 4 )
            );

            if (menuAmplio)
                menu.push_back("");

            menu.push_back(
                centrar( "[1]  Volver a correr el simulador (misma configuración)", Wtot - 4)
            );

            menu.push_back(
                centrar(
                    "[2]  Volver al menú de configuración",
                    Wtot - 4
                )
            );

            menu.push_back(
                centrar("[3]  Salir", Wtot - 4)
            );

            if (menuAmplio)
                menu.push_back("");

            vector<string> menuBox = cajaV(
                "OPCIONES",
                menu,
                Wtot
            );

            ostringstream o;

            for (size_t i = 0; i < cabBox.size(); i++)
                o << cabBox[i] << "\n";

            unir(o, izqBox, WL, derBox, WR);

            for (size_t i = 0; i < menuBox.size(); i++)
                o << menuBox[i] << "\n";

            return o.str();
        };

        auto lineas = [](const string& t) {
            return (int)count(t.begin(), t.end(), '\n');
        };

        const int disponibles = filasTerminal() - 2;

        string pantalla = armar(true, true, true);

        if (lineas(pantalla) > disponibles)
            pantalla = armar(true, false, true);

        if (lineas(pantalla) > disponibles)
            pantalla = armar(false, false, true);

        if (lineas(pantalla) > disponibles)
            pantalla = armar(false, false, false);

        limpiar();

        cout << pantalla << flush;

        return leerInt("Opción (1-3): ", 1, 3);
    }

    //portada y captura de datos

    static bool terminalChica() {
        int f = 0, c = 0;

        if (plat::tamano(f, c))
            return c < COLS_MIN || f < FILAS_MIN;

        return false;
    }

    static void portada() {
        limpiar();

        int inW = anchoTerminal() - 4;

        string bloques =
            color(C_LIBRE, "   libre   ") +
            color(C_OCUPADO, "    P1    ") +
            color(C_OCUPADO, "    P2    ") +
            color(C_LIBRE, "   libre   ") +
            color(C_OCUPADO, "    P3    ") +
            color(C_BUSCA, "  cpu  ") +
            color(C_ELEGIDO, "  ok  ");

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

        for (size_t i = 0; i < banner.size(); ++i)
            ls.push_back(
                ROSA() + NEG() + centrar(banner[i], inW) + RST()
            );

        ls.push_back("");

        ls.push_back(
            centrar(
                "Round Robin  +  Mejor Ajuste / Buddy System",
                inW
            )
        );

        ls.push_back("");
        ls.push_back(centrar(bloques, inW));
        ls.push_back("");

        caja(cout, "INICIO", ls, altoPantalla());

        for (int i = 0; i <= 30; i++) {
            cout << "\r  Cargando ["
                 << ROSA()
                 << string(i, '#')
                 << RST()
                 << string(30 - i, '.')
                 << "]" << flush;

            this_thread::sleep_for(chrono::milliseconds(40));
        }

        cout << "\n\n  Presiona ENTER para comenzar...";

        string t;
        getline(cin, t);
    }

    static int leerInt(const string& prompt, int lo, int hi) {
        string l;

        size_t k = prompt.find_first_not_of(' ');

        string p = k == string::npos
            ? prompt
            : prompt.substr(k);

        while (true) {
            cout << centroTxt(p) << flush;

            if (!getline(cin, l))
                exit(0);

            try {
                size_t q = 0;
                long long v = stoll(l, &q);
                if (q == l.size() &&
                    v >= (long long)lo &&
                    v <= (long long)hi) {
                    return (int)v;
                }
            }
            catch (...) {}

            cout << centroTxt(
                ROSA() +"Valor no valido: escribe un entero entre " +to_string(lo) + " y " + to_string(hi) +"." + RST()
            ) << "\n";
        }
    }

    static void pantallaConfig(const Config& c, int paso) {
        limpiar();

        const int inW = anchoTerminal() - 4;

        string campos[6] = {
            "Tamaño de memoria",
            "Tamaño máximo de proceso",
            "Quantum máximo del proceso",
            "Quantum del sistema",
            "Algoritmo de asignación",
            "Velocidad del simulador"
        };

        string val[6] = {
            to_string(c.memMB) + " MB",
            to_string(c.tamMax) + " KB",
            to_string(c.quantumMax),
            to_string(c.quantum),
            c.bestFit ? "Mejor Ajuste" : "Buddy System",
            to_string(c.velocidadMs) + " ms"
        };

        vector<string> banner = {
            u8" ██████╗ ██████╗ ███╗   ██╗███████╗██╗ ██████╗ ██╗   ██╗██████╗  █████╗  ██████╗██╗ ██████╗ ███╗   ██╗",
            u8"██╔════╝██╔═══██╗████╗  ██║██╔════╝██║██╔════╝ ██║   ██║██╔══██╗██╔══██╗██╔════╝██║██╔═══██╗████╗  ██║",
            u8"██║     ██║   ██║██╔██╗ ██║█████╗  ██║██║  ███╗██║   ██║██████╔╝███████║██║     ██║██║   ██║██╔██╗ ██║",
            u8"██║     ██║   ██║██║╚██╗██║██╔══╝  ██║██║   ██║██║   ██║██╔══██╗██╔══██║██║     ██║██║   ██║██║╚██╗██║",
            u8"╚██████╗╚██████╔╝██║ ╚████║██║     ██║╚██████╔╝╚██████╔╝██║  ██║██║  ██║╚██████╗██║╚██████╔╝██║ ╚████║",
            u8" ╚═════╝ ╚═════╝ ╚═╝  ╚═══╝╚═╝     ╚═╝ ╚═════╝  ╚═════╝ ╚═╝  ╚═╝╚═╝  ╚═╝ ╚═════╝╚═╝ ╚═════╝ ╚═╝  ╚═══╝"
        };

        vector<string> ls;

        ls.push_back("");

        for (size_t i = 0; i < banner.size(); ++i)
            ls.push_back(
                ROSA() + NEG() + centrar(banner[i], inW) + RST()
            );

        ls.push_back("");

        ls.push_back(
            centrar(
                NEG() +
                string("C O N F I G U R A C I Ó N   D E   L A   S I M U L A C I Ó N") +
                RST(),
                inW
            )
        );

        ls.push_back("");
        ls.push_back("");

        for (int i = 0; i < 6; i++) {
            string marca = i < paso
                ? "[x]"
                : (i == paso ? " > " : "[ ]");

            string fila = marca + "   " +
                rellenar(campos[i], 30) +
                rellenar(
                    i < paso ? NEG() + val[i] + RST() : string(""),
                    16
                );

            string txt = i == paso
                ? ROSA() + NEG() + fila + RST()
                : fila;

            ls.push_back(centrar(txt, inW));
            ls.push_back("");
        }

        int arriba = max(
            0,
            (altoPantalla() - (int)ls.size()) / 2
        );

        ls.insert(ls.begin(), (size_t)arriba, string(""));

        caja(cout, "CONFIGURACIÓN", ls, altoPantalla());

        cout << "\n";
    }

    static Config pedirConfig() {
        Config c;

        pantallaConfig(c, 0);

        cout << centroTxt("1) 1 MB    2) 4 MB    3) 8 MB") << "\n";

        int opcionMem = leerInt("  Opcion de memoria: ", 1, 3);

        c.memMB = (opcionMem == 1 ? 1 : opcionMem == 2 ? 4 : 8);

        pantallaConfig(c, 1);

        c.tamMax = leerInt(
            "  Tamaño máximo de proceso en KB (1-" +
            to_string(c.memMB * 1024) + "): ",
            1,
            c.memMB * 1024
        );

        pantallaConfig(c, 2);

        c.quantumMax = leerInt(
            "  Quantum máximo del proceso (sin limite superior, >= 1): ",
            1,
            INT_MAX
        );

        pantallaConfig(c, 3);

        c.quantum = leerInt(
            "  Quantum del sistema (1-" +
            to_string(c.quantumMax) + "): ",
            1,
            c.quantumMax
        );

        pantallaConfig(c, 4);

        cout << centroTxt("1) Mejor Ajuste    2) Buddy System") << "\n";

        c.bestFit = (leerInt("  Opcion: ", 1, 2) == 1);

        pantallaConfig(c, 5);

        c.velocidadMs = leerInt(
            "  Velocidad del simulador en ms (100-10000): ",
            100,
            10000
        );

        // No permite iniciar la simulacion hasta que la terminal tenga el tamaño minimo.

        while (terminalChica()) {
            pantallaConfig(c, 6);

            int colsAct = 0;
            int filasAct = 0;

            plat::tamano(filasAct, colsAct);

            cout << centroTxt(
                ROSA() +
                "No se puede iniciar aun: agranda la terminal a minimo " +
                to_string(COLS_MIN) + " columnas x " +
                to_string(FILAS_MIN) + " filas" +
                " (actual: " + to_string(colsAct) +
                "x" + to_string(filasAct) + ")." +
                RST()
            ) << "\n";

            cout << centroTxt(
                "Presiona ENTER para reintentar una vez ajustada la ventana..."
            );

            string reintento;

            if (!getline(cin, reintento))
                exit(0);
        }

        pantallaConfig(c, 6);

        cout << centroTxt("ENTER para iniciar la simulacion...");

        string t;
        getline(cin, t);

        return c;
    }
};