/*
 * +==========================================================+
 * |         BLACKJACK - Simulador en C++                    |
 * |  Multijugador | POO | Herencia | Polimorfismo            |
 * |  Fichas persistentes por jugador                        |
 * +==========================================================+
 *
 * POO aplicada:
 *  - Participante  : clase base abstracta (herencia y polimorfismo)
 *  - Dealer        : hereda de Participante, implementa debeHit()
 *  - Jugador       : hereda de Participante, implementa debeHit()
 *
 * Caracteristicas:
 *  - 1 a 3 jugadores humanos + dealer
 *  - Fichas guardadas en "fichas.txt" (persisten entre sesiones)
 *  - Si el jugador ya existe, carga sus fichas anteriores
 *  - Hit, Stand, Double Down, Split (hasta 3), Surrender
 *  - Blackjack natural paga 3:2
 *  - As cuenta como 1 u 11 automaticamente
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <random>
#include <chrono>
#include <limits>

// ---------------------------------------------
//  CONSTANTES
// ---------------------------------------------
const int APUESTA_MIN    = 1;
const int APUESTA_MAX    = 1000;
const int FICHAS_INICIO  = 1000;
const int MAX_SPLITS     = 3;
const int MAX_JUGADORES  = 3;
const std::string ARCHIVO_FICHAS = "fichas.txt";

// ---------------------------------------------
//  ENUMERACIONES
// ---------------------------------------------
enum Palo  { PICAS, CORAZONES, DIAMANTES, TREBOLES };
enum Valor { DOS=2, TRES, CUATRO, CINCO, SEIS, SIETE,
             OCHO, NUEVE, DIEZ, JOTA, REINA, REY, AS };

// ---------------------------------------------
//  CARTA
// ---------------------------------------------
struct Carta {
    Palo  palo;
    Valor valor;

    int puntos() const {
        if (valor >= DIEZ && valor <= REY) return 10;
        if (valor == AS) return 11;
        return static_cast<int>(valor);
    }

    std::string strValor() const {
        switch (valor) {
            case DOS:    return "2";
            case TRES:   return "3";
            case CUATRO: return "4";
            case CINCO:  return "5";
            case SEIS:   return "6";
            case SIETE:  return "7";
            case OCHO:   return "8";
            case NUEVE:  return "9";
            case DIEZ:   return "10";
            case JOTA:   return "J";
            case REINA:  return "Q";
            case REY:    return "K";
            case AS:     return "A";
        }
        return "?";
    }

    std::string strPalo() const {
        switch (palo) {
            case PICAS:     return "P";
            case CORAZONES: return "C";
            case DIAMANTES: return "D";
            case TREBOLES:  return "T";
        }
        return "?";
    }

    std::string str() const {
        return "[" + strValor() + strPalo() + "]";
    }
};

// ---------------------------------------------
//  MAZO
// ---------------------------------------------
class Mazo {
    std::vector<Carta> cartas;
    std::mt19937 rng;
    int indice;

public:
    Mazo()
        : rng(static_cast<unsigned>(
              std::chrono::steady_clock::now().time_since_epoch().count())),
          indice(0)
    {
        construir();
        barajar();
    }

    void construir() {
        cartas.clear();
        indice = 0;
        for (int p = PICAS; p <= TREBOLES; ++p)
            for (int v = DOS; v <= AS; ++v) {
                Carta c;
                c.palo  = static_cast<Palo>(p);
                c.valor = static_cast<Valor>(v);
                cartas.push_back(c);
            }
    }

    void barajar() {
        std::shuffle(cartas.begin(), cartas.end(), rng);
        indice = 0;
        std::cout << "\n  [Mazo barajado -- 52 cartas listas]\n";
    }

    Carta repartir() {
        if (indice >= (int)cartas.size() - 15) {
            std::cout << "\n  *** Mazo casi agotado. Rebarajando... ***\n";
            construir();
            barajar();
        }
        return cartas[indice++];
    }

    int restantes() const { return (int)cartas.size() - indice; }
};

// ---------------------------------------------
//  MANO
// ---------------------------------------------
class Mano {
public:
    std::vector<Carta> cartas;
    int  apuesta;
    bool dobladaDown;
    bool rendida;
    bool terminada;

    Mano(int ap = 0)
        : apuesta(ap), dobladaDown(false), rendida(false), terminada(false) {}

    void agregar(Carta c) { cartas.push_back(c); }

    int valor() const {
        int total = 0, ases = 0;
        for (const auto& c : cartas) {
            total += c.puntos();
            if (c.valor == AS) ++ases;
        }
        while (total > 21 && ases > 0) { total -= 10; --ases; }
        return total;
    }

    bool esBust()      const { return valor() > 21; }
    bool esBlackjack() const { return cartas.size() == 2 && valor() == 21; }
    bool esPar()       const {
        return cartas.size() == 2 &&
               cartas[0].puntos() == cartas[1].puntos();
    }

    std::string mostrar(bool ocultarSegunda = false) const {
        std::string s;
        for (size_t i = 0; i < cartas.size(); ++i) {
            if (i == 1 && ocultarSegunda) s += "[??]";
            else                          s += cartas[i].str();
            if (i + 1 < cartas.size()) s += " ";
        }
        return s;
    }
};

// =============================================
//  CLASE BASE: Participante  (HERENCIA)
//  Clase abstracta de la que heredan Dealer
//  y Jugador. Define la interfaz comun.
// =============================================
class Participante {
public:
    std::string nombre;
    Mano        manoBase;   // mano principal usada por el dealer

    Participante(const std::string& n)
        : nombre(n), manoBase(0) {}

    virtual ~Participante() {}

    // METODO VIRTUAL PURO: obliga a cada clase hija
    // a definir su propia logica de pedir carta.
    // Esto es POLIMORFISMO.
    virtual bool debeHit() const = 0;

    // Metodo virtual con implementacion por defecto.
    // Cada clase hija puede sobreescribirlo (override).
    virtual void mostrarEstado() const {
        std::cout << "  Participante: " << nombre << "\n";
    }

    void recibirCarta(Carta c) { manoBase.agregar(c); }
    void resetManoBase()       { manoBase = Mano(0);  }
};

// =============================================
//  CLASE HIJA: Dealer  (hereda de Participante)
// =============================================
class Dealer : public Participante {
public:
    Dealer() : Participante("Dealer") {}

    // POLIMORFISMO: implementacion propia de debeHit()
    // El dealer pide carta automaticamente si tiene menos de 17
    bool debeHit() const override {
        return manoBase.valor() < 17;
    }

    void mostrarEstado() const override {
        std::cout << "  Dealer -- mano actual: ["
                  << manoBase.valor() << "]\n";
    }

    void reset() { resetManoBase(); }
};

// =============================================
//  CLASE HIJA: Jugador  (hereda de Participante)
// =============================================
class Jugador : public Participante {
public:
    int               fichas;
    std::vector<Mano> manos;   // puede tener varias manos por split

    Jugador(const std::string& n, int f)
        : Participante(n), fichas(f) {}

    // POLIMORFISMO: implementacion propia de debeHit()
    // El jugador decide manualmente, el programa no lo hace por el
    bool debeHit() const override {
        return false;
    }

    void mostrarEstado() const override {
        std::cout << "  Jugador: " << nombre
                  << " -- Fichas: $" << fichas << "\n";
    }

    void resetManos()          { manos.clear(); }
    bool puedeApostar(int n)   const { return fichas >= n; }
    void cobrar(int n)         { fichas -= n; }
    void pagar(int n)          { fichas += n; }
};

// ---------------------------------------------
//  PERSISTENCIA DE FICHAS
//  Guarda y carga fichas de cada jugador
//  en un archivo de texto plano (fichas.txt)
// ---------------------------------------------

// Carga todo el archivo y devuelve un mapa nombre -> fichas
std::map<std::string, int> cargarFichas() {
    std::map<std::string, int> datos;
    std::ifstream archivo(ARCHIVO_FICHAS);
    if (!archivo.is_open()) return datos;

    std::string linea;
    while (std::getline(archivo, linea)) {
        // Formato de cada linea: "nombre fichas"
        std::istringstream ss(linea);
        std::string nom;
        int fich;
        if (ss >> nom >> fich)
            datos[nom] = fich;
    }
    return datos;
}

// Guarda el mapa completo de vuelta al archivo
void guardarFichas(const std::map<std::string, int>& datos) {
    std::ofstream archivo(ARCHIVO_FICHAS);
    for (const auto& par : datos)
        archivo << par.first << " " << par.second << "\n";
}

// Obtiene las fichas de un jugador (o las iniciales si es nuevo)
int obtenerFichas(const std::string& nombre,
                  std::map<std::string, int>& datos)
{
    auto it = datos.find(nombre);
    if (it != datos.end()) return it->second;
    datos[nombre] = FICHAS_INICIO;
    return FICHAS_INICIO;
}

// Actualiza las fichas de un jugador en el mapa
void actualizarFichas(const std::string& nombre, int fichas,
                      std::map<std::string, int>& datos)
{
    datos[nombre] = fichas;
}

// ---------------------------------------------
//  UTILIDADES DE CONSOLA
// ---------------------------------------------
void limpiarPantalla() {
    std::cout << "\033[2J\033[H";
}

void pausar() {
    std::cout << "\n  Presiona ENTER para continuar...";
    std::cin.get();
}

void linea(char c = '-', int n = 60) {
    std::cout << "  ";
    for (int i = 0; i < n; ++i) std::cout << c;
    std::cout << "\n";
}

int leerEntero(const std::string& prompt, int minVal, int maxVal) {
    int val;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val && val >= minVal && val <= maxVal) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "  Entrada invalida. Ingresa entre "
                  << minVal << " y " << maxVal << ".\n";
    }
}

char leerOpcion(const std::string& prompt, const std::string& opciones) {
    while (true) {
        std::cout << prompt;
        std::string entrada;
        std::getline(std::cin, entrada);
        if (!entrada.empty()) {
            char c = static_cast<char>(
                std::tolower((unsigned char)entrada[0]));
            if (opciones.find(c) != std::string::npos) return c;
        }
        std::cout << "  Opcion no valida. Elige: [" << opciones << "]\n";
    }
}

// ---------------------------------------------
//  MOSTRAR MESA (multijugador)
// ---------------------------------------------
void mostrarMesa(const std::vector<Jugador>& jugadores,
                 const Dealer& dealer,
                 int jugActivo, int indMano,
                 bool ocultarDealer = true)
{
    limpiarPantalla();
    linea('=');
    std::cout << "  BLACKJACK   |   Cartas: "
              << "  (palos: P=Picas C=Corazones D=Diamantes T=Treboles)\n";
    linea('=');

    // Mostrar mano del dealer
    std::cout << "\n  [DEALER]:  " << dealer.manoBase.mostrar(ocultarDealer);
    if (!ocultarDealer)
        std::cout << "  [" << dealer.manoBase.valor() << "]";
    else
        std::cout << "  [??]";
    std::cout << "\n\n";
    linea();

    // Mostrar manos de todos los jugadores
    for (int j = 0; j < (int)jugadores.size(); ++j) {
        const Jugador& jug = jugadores[j];
        std::string marca = (j == jugActivo) ? " <<< TURNO" : "";
        std::cout << "  [" << jug.nombre << "]"
                  << "  Fichas: $" << jug.fichas
                  << marca << "\n";

        for (int i = 0; i < (int)jug.manos.size(); ++i) {
            const Mano& m = jug.manos[i];
            std::string activo = (j == jugActivo && i == indMano
                                  && !m.terminada) ? " <--" : "";
            std::cout << "    Mano " << (i+1)
                      << " ($" << m.apuesta << "): "
                      << m.mostrar() << "  [" << m.valor() << "]";
            if (m.esBlackjack())                            std::cout << " * BLACKJACK *";
            if (m.esBust())                                 std::cout << " BUST";
            if (m.rendida)                                  std::cout << " RENDIDO";
            if (m.terminada && !m.esBust() && !m.rendida)  std::cout << " (plantado)";
            std::cout << activo << "\n";
        }
        std::cout << "\n";
    }
    linea();
}

// ---------------------------------------------
//  TURNO DE UN JUGADOR (una mano)
// ---------------------------------------------
void turnoMano(Mano& mano, Jugador& jug,
               const Dealer& dealer,
               const std::vector<Jugador>& todos,
               Mazo& mazo,
               int jugIdx, int indMano, int splitCount)
{
    if (mano.esBlackjack()) { mano.terminada = true; return; }

    bool primera = true;

    while (!mano.terminada) {
        mostrarMesa(todos, dealer, jugIdx, indMano, true);
        if (mano.esBust()) { mano.terminada = true; break; }

        std::string ops = "hs";
        std::cout << "  " << jug.nombre << ", que deseas hacer?\n";
        std::cout << "    [H] Hit        - Pedir carta\n";
        std::cout << "    [S] Stand      - Plantarse\n";

        bool puedeDouble = primera && jug.puedeApostar(mano.apuesta);
        if (puedeDouble) {
            std::cout << "    [D] Double Down - Doblar apuesta, 1 carta\n";
            ops += "d";
        }

        bool puedeSplit = primera && mano.esPar()
                       && splitCount < MAX_SPLITS
                       && jug.puedeApostar(mano.apuesta);
        if (puedeSplit) {
            std::cout << "    [P] Split      - Separar par en dos manos\n";
            ops += "p";
        }

        bool puedeSurrender = primera && splitCount == 0;
        if (puedeSurrender) {
            std::cout << "    [R] Rendirse   - Recuperar la mitad\n";
            ops += "r";
        }

        char opc = leerOpcion("\n  Tu eleccion: ", ops);

        if (opc == 'h') {
            mano.agregar(mazo.repartir());
            primera = false;
            if (mano.esBust()) {
                mostrarMesa(todos, dealer, jugIdx, indMano, true);
                std::cout << "  BUST! Te pasaste de 21.\n";
                mano.terminada = true;
                pausar();
            }
        }
        else if (opc == 's') {
            mano.terminada = true;
        }
        else if (opc == 'd') {
            jug.cobrar(mano.apuesta);
            mano.apuesta    *= 2;
            mano.dobladaDown = true;
            mano.agregar(mazo.repartir());
            mano.terminada = true;
            mostrarMesa(todos, dealer, jugIdx, indMano, true);
            if (mano.esBust())
                std::cout << "  Double Down -- BUST!\n";
            else
                std::cout << "  Double Down -- OK. Total: "
                          << mano.valor() << "\n";
            pausar();
        }
        else if (opc == 'p') {
            Carta c2 = mano.cartas[1];
            mano.cartas.pop_back();
            jug.cobrar(mano.apuesta);

            Mano nuevaMano(mano.apuesta);
            nuevaMano.agregar(c2);
            mano.agregar(mazo.repartir());
            nuevaMano.agregar(mazo.repartir());

            jug.manos.insert(jug.manos.begin() + indMano + 1, nuevaMano);
            turnoMano(mano, jug, dealer, todos, mazo,
                      jugIdx, indMano, splitCount + 1);
            return;
        }
        else if (opc == 'r') {
            jug.pagar(mano.apuesta / 2);
            mano.rendida   = true;
            mano.terminada = true;
            mostrarMesa(todos, dealer, jugIdx, indMano, true);
            std::cout << "  Rendido. Se te devuelve $"
                      << (mano.apuesta / 2) << "\n";
            pausar();
        }
    }
}

// ---------------------------------------------
//  TURNO DEL DEALER
// ---------------------------------------------
void turnoDealer(Dealer& dealer, Mazo& mazo,
                 const std::vector<Jugador>& jugadores)
{
    mostrarMesa(jugadores, dealer, -1, -1, false);
    std::cout << "  El dealer revela su carta oculta...\n";
    
    pausar();

    // Aqui usamos el polimorfismo: llamamos debeHit()
    // sin saber internamente como lo implementa Dealer
    while (dealer.debeHit()) {
        dealer.recibirCarta(mazo.repartir());
        mostrarMesa(jugadores, dealer, -1, -1, false);
        std::cout << "  Dealer pide carta. Total: "
                  << dealer.manoBase.valor() << "\n";
        pausar();
    }

    if (dealer.manoBase.esBust())
        std::cout << "  El dealer se paso de 21! (BUST)\n";
    else
        std::cout << "  El dealer se planta con "
                  << dealer.manoBase.valor() << ".\n";
    pausar();
}

// ---------------------------------------------
//  RESOLVER APUESTAS DE UN JUGADOR
// ---------------------------------------------
void resolverJugador(Jugador& jug, const Dealer& dealer) {
    int  dVal  = dealer.manoBase.valor();
    bool dBust = dealer.manoBase.esBust();
    bool dBJ   = dealer.manoBase.esBlackjack();

    std::cout << "  ---- " << jug.nombre << " ----\n";

    for (size_t i = 0; i < jug.manos.size(); ++i) {
        const Mano& m  = jug.manos[i];
        int          jv = m.valor();

        std::cout << "  Mano " << (i+1) << ": " << m.mostrar(false)
                  << "  [" << jv << "]  Apuesta: $" << m.apuesta << "\n"
                  << "    -> ";

        if (m.rendida) {
            std::cout << "RENDIDO (ya se devolvio $"
                      << m.apuesta/2 << ")\n";
            continue;
        }
        if (m.esBust()) {
            std::cout << "BUST -- pierdes $" << m.apuesta << "\n";
            continue;
        }
        if (m.esBlackjack() && !dBJ) {
            int gan = m.apuesta * 3 / 2;
            jug.pagar(m.apuesta + gan);
            std::cout << "BLACKJACK! -- ganas $" << gan << "\n";
            continue;
        }
        if (m.esBlackjack() && dBJ) {
            jug.pagar(m.apuesta);
            std::cout << "EMPATE (ambos Blackjack) -- devuelve $"
                      << m.apuesta << "\n";
            continue;
        }
        if (dBJ) {
            std::cout << "Dealer Blackjack -- pierdes $"
                      << m.apuesta << "\n";
            continue;
        }
        if (dBust) {
            jug.pagar(m.apuesta * 2);
            std::cout << "Dealer BUST -- ganas $" << m.apuesta << "\n";
            continue;
        }
        if (jv > dVal) {
            jug.pagar(m.apuesta * 2);
            std::cout << "GANAS (" << jv << " > " << dVal
                      << ") -- +$" << m.apuesta << "\n";
        } else if (jv == dVal) {
            jug.pagar(m.apuesta);
            std::cout << "EMPATE (" << jv << " = " << dVal
                      << ") -- devuelve $" << m.apuesta << "\n";
        } else {
            std::cout << "PIERDES (" << jv << " < " << dVal
                      << ") -- -$" << m.apuesta << "\n";
        }
    }
    std::cout << "  Fichas de " << jug.nombre
              << ": $" << jug.fichas << "\n\n";
}

// ---------------------------------------------
//  RONDA COMPLETA
// ---------------------------------------------
void jugarRonda(std::vector<Jugador>& jugadores, Dealer& dealer,
                Mazo& mazo)
{
    limpiarPantalla();
    linea('=');
    std::cout << "  NUEVA RONDA   Cartas restantes: "
              << mazo.restantes() << "\n";
    linea('=');

    // -- Apuestas de todos los jugadores --
    dealer.reset();
    for (auto& jug : jugadores) {
        jug.resetManos();
        if (jug.fichas < APUESTA_MIN) {
            std::cout << "  " << jug.nombre
                      << " no tiene fichas suficientes. Se salta.\n";
            continue;
        }
        int maxAp   = std::min(APUESTA_MAX, jug.fichas);
        int apuesta = leerEntero(
            "\n  " + jug.nombre + ", ingresa tu apuesta ($"
            + std::to_string(APUESTA_MIN) + " - $"
            + std::to_string(maxAp) + "): $",
            APUESTA_MIN, maxAp
        );
        jug.cobrar(apuesta);
        Mano m(apuesta);
        jug.manos.push_back(m);
    }

    // -- Reparto inicial: 2 cartas a cada jugador y dealer --
    // Primer turno de reparto
    for (auto& jug : jugadores)
        if (!jug.manos.empty())
            jug.manos[0].agregar(mazo.repartir());
    dealer.recibirCarta(mazo.repartir());

    // Segundo turno de reparto
    for (auto& jug : jugadores)
        if (!jug.manos.empty())
            jug.manos[0].agregar(mazo.repartir());
    dealer.recibirCarta(mazo.repartir());

    // -- Turno de cada jugador --
    for (int j = 0; j < (int)jugadores.size(); ++j) {
        Jugador& jug = jugadores[j];
        if (jug.manos.empty()) continue;

        std::cout << "\n  === Turno de " << jug.nombre << " ===\n";
        pausar();

        for (int i = 0; i < (int)jug.manos.size(); ++i)
            if (!jug.manos[i].terminada)
                turnoMano(jug.manos[i], jug, dealer,
                          jugadores, mazo, j, i, 0);
    }

    // -- Verificar si alguno tiene mano viva --
    bool hayManoViva = false;
    for (const auto& jug : jugadores)
        for (const auto& m : jug.manos)
            if (!m.esBust() && !m.rendida) {
                hayManoViva = true;
                break;
            }

    // -- Turno del dealer --
    if (hayManoViva)
        turnoDealer(dealer, mazo, jugadores);

    // -- Resultados --
    limpiarPantalla();
    linea('=');
    std::cout << "  RESULTADOS DE LA RONDA\n";
    linea('=');
    std::cout << "\n  Dealer: " << dealer.manoBase.mostrar(false)
              << "  [" << dealer.manoBase.valor() << "]";
    if (dealer.manoBase.esBust())      std::cout << "  BUST";
    if (dealer.manoBase.esBlackjack()) std::cout << "  BLACKJACK";
    std::cout << "\n\n";

    for (auto& jug : jugadores)
        if (!jug.manos.empty())
            resolverJugador(jug, dealer);

    linea('=');
    pausar();
}

// ---------------------------------------------
//  PANTALLA DE BIENVENIDA
// ---------------------------------------------
void bienvenida() {
    limpiarPantalla();
    linea('=');
    std::cout << "\n";
    std::cout << "     ____  _            _        _            _    \n";
    std::cout << "    | __ )| | __ _  ___| | __   | | __ _  ___| | __\n";
    std::cout << "    |  _ \\| |/ _` |/ __| |/ /   | |/ _` |/ __| |/ /\n";
    std::cout << "    | |_) | | (_| | (__|   <  _ | | (_| | (__|   < \n";
    std::cout << "    |____/|_|\\__,_|\\___|_|\\_\\(_)/ |\\__,_|\\___|_|\\_\\\n";
    std::cout << "                              |__/                   \n";
    std::cout << "\n";
    linea('=');
    std::cout << "  Palos: P=Picas  C=Corazones  D=Diamantes  T=Treboles\n\n";
    std::cout << "  REGLAS:\n";
    std::cout << "   - 1 a " << MAX_JUGADORES << " jugadores humanos + dealer\n";
    std::cout << "   - Llega a 21 sin pasarte para ganar al dealer\n";
    std::cout << "   - El dealer pide cartas hasta llegar a 17+\n";
    std::cout << "   - Blackjack natural paga 3:2\n";
    std::cout << "   - Opciones: Hit, Stand, Double Down, Split, Surrender\n";
    std::cout << "   - Fichas iniciales: $" << FICHAS_INICIO << "\n";
    std::cout << "   - Las fichas se guardan y recuperan por nombre\n\n";
    linea('=');
    std::cout << "\n";
}

// ---------------------------------------------
//  MAIN
// ---------------------------------------------
int main() {
    bienvenida();

    // Cargar fichas guardadas
    std::map<std::string, int> registroFichas = cargarFichas();

    // Registrar jugadores
    int numJugadores = leerEntero(
        "  Cuantos jugadores van a jugar? (1 - "
        + std::to_string(MAX_JUGADORES) + "): ",
        1, MAX_JUGADORES
    );

    std::vector<Jugador> jugadores;
    for (int i = 0; i < numJugadores; ++i) {
        std::string nombre;
        std::cout << "  Nombre del jugador " << (i+1) << ": ";
        std::getline(std::cin, nombre);
        if (nombre.empty()) nombre = "Jugador" + std::to_string(i+1);

        int fichas = obtenerFichas(nombre, registroFichas);

        if (registroFichas.count(nombre) &&
            registroFichas[nombre] != FICHAS_INICIO)
        {
            std::cout << "  Bienvenido de vuelta, " << nombre
                      << "! Tus fichas: $" << fichas << "\n";
        } else {
            std::cout << "  Bienvenido, " << nombre
                      << "! Fichas iniciales: $" << fichas << "\n";
        }

        jugadores.push_back(Jugador(nombre, fichas));
    }

    Dealer dealer;
    Mazo   mazo;
    pausar();

    bool jugando = true;
    while (jugando) {
        // Verificar si todos se quedaron sin fichas
        bool todosElim = true;
        for (const auto& j : jugadores)
            if (j.fichas >= APUESTA_MIN) { todosElim = false; break; }

        if (todosElim) {
            limpiarPantalla();
            linea('=');
            std::cout << "\n  Todos los jugadores se quedaron sin fichas!\n";
            std::cout << "  Fin del juego.\n\n";
            linea('=');
            break;
        }

        jugarRonda(jugadores, dealer, mazo);

        // Guardar fichas despues de cada ronda
        for (const auto& j : jugadores)
            actualizarFichas(j.nombre, j.fichas, registroFichas);
        guardarFichas(registroFichas);

        limpiarPantalla();
        linea('=');
        std::cout << "  Estado actual:\n";
        for (const auto& j : jugadores)
            std::cout << "   " << j.nombre << ": $" << j.fichas << "\n";
        linea('=');

        char opc = leerOpcion(
            "  Otra ronda? [J]ugar / [S]alir: ", "js");
        if (opc == 's') jugando = false;
    }

    // Guardar fichas al salir
    for (const auto& j : jugadores)
        actualizarFichas(j.nombre, j.fichas, registroFichas);
    guardarFichas(registroFichas);

    limpiarPantalla();
    linea('=');
    std::cout << "\n  Hasta pronto!\n\n";
    for (const auto& j : jugadores) {
        std::cout << "  " << j.nombre
                  << " -- Fichas finales: $" << j.fichas;
        if (j.fichas > FICHAS_INICIO)
            std::cout << "  (+$" << (j.fichas - FICHAS_INICIO) << ")";
        else if (j.fichas < FICHAS_INICIO)
            std::cout << "  (-$" << (FICHAS_INICIO - j.fichas) << ")";
        else
            std::cout << "  (sin cambios)";
        std::cout << "\n";
    }
    std::cout << "\n  Fichas guardadas en " << ARCHIVO_FICHAS << "\n";
    linea('=');
    std::cout << "\n";

    return 0;
}