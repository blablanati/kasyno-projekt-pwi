#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <random>
#include <stdexcept>
#include <thread>
#include <chrono>
#include <cctype>
using namespace std;
using Pieniadze = unsigned long long;
const Pieniadze LIMIT = 1000000000000ULL;
const Pieniadze MIN_STAWKA = 10;
const Pieniadze BILANS_PO_RESECIE = 1000;
const string PLIK = "bilans.txt";
//style i kolor
const string KURSYWA = "\033[3m";
const string PODKRESL = "\033[4m";
const string ZAMIENKOLORY = "\033[7m";
const string RESET = "\033[0m";
const string CLEAR = "\033[H\033[2J";
const string BOLD = "\033[1m";
const string DIM = "\033[2m";
const string BRAZOWY = "\033[38;2;105;55;20m";
const string BLACK = "\033[30m";
const string RED = "\033[31m";
const string GREEN = "\033[32m";
const string YELLOW = "\033[33m";
const string SZARY = "\033[38;2;125;125;125m";
const string MAGENTA = "\033[35m";
const string CYAN = "\033[36m";
const string WHITE = "\033[37m";
const string NWIERSZYG = "\033[nA";
const string NWIERSZYD = "\033[nB";
const string NKOLUMNP = "\033[nC";
const string NKOLUMNL = "\033[nL";
//czyszczenie ekranu
const string KURSOR_KONIEC = "\033[0J";
const string KURSOR_POCZ = "\033[1J";
const string CALOSC = "\033[2J";
const string CALOSC_SCROLL = "\033[3J";
//czyszczenie linii
const string KURSOR_KONIECL = "\033[0K";
const string KURSOR_POCZL = "\033[1K";
const string KURSOR_BEZKURSORA = "\033[2K";
//widoczność kursora
const string POKAZ = "\033[? 25l";	
const string UKRYJ = "\033[? 25h";
//alternatywny ekran
const string NOWY = "\033[? 1049h";
const string WROC = "\033[? 1049l";

struct PowrotDoMenu {};

Pieniadze dodaj(Pieniadze a, Pieniadze b) {
    if (a > LIMIT - b) {
        throw overflow_error("Przekroczono limit pieniedzy.");
    }
    return a + b;
}
Pieniadze odejmij(Pieniadze a, Pieniadze b) {
    if (b > a) {
        throw runtime_error("Nie masz wystarczajacych srodkow.");
    }
    return a - b;
}
Pieniadze tekstNaLiczbe(const string& tekst) {
    if (tekst.empty()) {
        throw runtime_error("Nie wpisano liczby.");
    }
    for (char znak : tekst) {
        if (znak < '0' or znak>'9') {
            throw runtime_error("Wpisz samą liczbe, bez kropek i spacji.");
        }
    }
    try {
        return stoull(tekst);
    }
    catch (const out_of_range&) {
        throw runtime_error("Wpisana liczba jest za duza.");
    }
    catch (const invalid_argument&) {
        throw runtime_error("Podany tekst nie jest interpretowalny jako liczba.");
    }
}
Pieniadze wczytajBilans() {
    ifstream plik(PLIK);
    string tekst;
    if (!plik or !getline(plik, tekst)) {
        throw runtime_error("Nie można odczytać " + PLIK + ".");
    }
    while (!tekst.empty() and (tekst.back() == '\r' or tekst.back() == ' ' or tekst.back() == '\t')) {
        tekst.pop_back();
    }
    while (!tekst.empty() and (tekst.front() == ' ' or tekst.front() == '\t')) {
        tekst.erase(0, 1);
    }
    Pieniadze bilans = tekstNaLiczbe(tekst);
    if (bilans > LIMIT) {
        throw runtime_error("Bilans w pliku przekracza limit (" + to_string(LIMIT) + "). Popraw go.");
    }
    return bilans;
}
void zapiszBilans(Pieniadze bilans) {
    ofstream plik(PLIK);
    if (!plik) {
        throw runtime_error("Nie można zapisać " + PLIK + ".");
    }
    plik << bilans << '\n';
    plik.flush();
    if (!plik) {
        throw runtime_error("Błąd zapisu bilansu.");
    }
}
Pieniadze wczytajStawke(Pieniadze bilans) {
    while (true) {
        cout << BOLD << KURSYWA << "\nTwoj bilans: " << bilans << "\nPodaj stawkę, jaką chcesz grać w ruletkę (minimum " << MIN_STAWKA << ", 0 = powrót do menu): " << RESET;
        string tekst;
        if (!getline(cin, tekst)) {
            return 0; // Koniec strumienia (EOF)
        }
        while (!tekst.empty() && (tekst.back() == '\r' || tekst.back() == ' ' || tekst.back() == '\t')) {
            tekst.pop_back();
        }
        try {
            Pieniadze stawka = tekstNaLiczbe(tekst);

            if (stawka == 0) return 0;
            if (stawka < MIN_STAWKA) {
                cout << "Błąd: Minimalna stawka to " << MIN_STAWKA << ".\n";
                continue;
            }
            if (stawka > bilans) {
                cout << "Błąd: Nie masz tyle pieniędzy.\n";
                continue;
            }
            cout << CLEAR;
            return stawka;
        }
        catch (const exception&) {
            cout << "Błąd: Podaj poprawną liczbę.\n";
        }
    }
}
int losuj(mt19937_64& generator, int minimum, int maksimum) {
    uniform_int_distribution<int> rozklad(minimum, maksimum);
    return rozklad(generator);
}

//Część wspólna dla obu ruletek
void pokazRozniceRuletki() {
    cout << BOLD << YELLOW << "\n=== RULETKA EUROPEJSKA VS AMERYKAŃSKA ===\n" << RESET;
    cout << BOLD << KURSYWA;
    cout << "1. Liczba pól: Europejska ma 37 pól (0 oraz 1-36). Amerykańska ma 38 pól (dodatkowe 00).\n";
    cout << "2. Szanse wygranej: Wypłaty są identyczne, więc wersja europejska jest korzystniejsza dla gracza.\n";
    cout << "3. Dodatkowy zakład: W wersji amerykańskiej możesz obstawić piątkę (0, 00, 1, 2, 3) z wypłatą 6:1.\n\n";
    cout << RESET;
}
void PowitanieRuletka()
{
    cout << BOLD << KURSYWA;
    cout << "Witaj w grze Ruletka! Jestem Krysia i będę dzisiaj Twoim krupierem! Wpisz proszę swój pseudonim i zaczynajmy!" << endl;
    cout << RESET;
    string pseudonim;
    getline(cin, pseudonim);
    cout << CLEAR;
}
void banerRuletka()
{
    cout << BOLD << YELLOW;
    cout << R"(   ____  _   _ _     _____ _____ _  __    _    )" << '\n';
    cout << R"(  |  _ \| | | | |   | ____|_   _| |/ /   / \   )" << '\n';
    cout << R"(  | |_) | | | | |   |  _|   | | | ' /   / _ \  )" << '\n';
    cout << R"(  |  _ <| |_| | |___| |___  | | | . \  / ___ \ )" << '\n';
    cout << R"(  |_| \_\\___/|_____|_____| |_| |_|\_\/_/   \_\)" << '\n';
    cout << RESET << '\n';
}
char wybierzWariantRuletki()
{
    while (true) {
        banerRuletka(); 
        cout << BOLD << KURSYWA;
        cout << "Wybierz proszę wariant ruletki, w który chcesz zagrać:" << endl;
        cout << "  'E' - Ruletka Europejska" << endl;
        cout << "  'A' - Ruletka Amerykańska" << endl;
        cout << "  'R' - Różnice między wariantami" << endl;
        cout << "  'W' - Wyjście z gry" << endl;
        cout << RESET;
        string linia;
        if (!getline(cin, linia)) {
            return 'W';
        }
        cout << CLEAR;
        char opcja = linia.empty() ? ' ' : static_cast<char>(toupper(static_cast<unsigned char>(linia[0])));
        if (opcja == 'R') {
            banerRuletka(); 
            pokazRozniceRuletki();
            cout << DIM << "Naciśnij Enter, aby wrócić do menu..." << RESET;
            getline(cin, linia);
            cout << CLEAR;
            continue;
        }
        if (opcja == 'E' || opcja == 'A' || opcja == 'W') {
            return opcja;
        }
        cout << RED << "Nieznana opcja! Wybierz E, A, R lub W.\n\n" << RESET;
    }
}

Pieniadze Mnoznik(string zaklad, Pieniadze stawka) {
    if (zaklad == "A1" or zaklad == "A2" or zaklad == "A3") { //kolor; parzystosc(nieparzystosc); niskie(lub wysokie)
        return 1 * stawka;
    }
    else if (zaklad == "B1") { //konkretna liczba
        return 35 * stawka;
    }
    else if (zaklad == "B2") { //kolumny; tuziny
        return 2 * stawka;
    }
    else if (zaklad == "B3") { //corner
        return 8 * stawka;
    }
    else if (zaklad == "B4") { //pary
        return 5 * stawka;
    }
    else if (zaklad == "B5") { //street
        return 11 * stawka;
    }
    else if (zaklad == "B6") { //six line
        return 5 * stawka;
    }
	else if (zaklad == "B7") { //piątka - występuje tylko w wersji Amerykańskiej
		return 6 * stawka;
	}
    return 0;
}
string WylosowanyKolor(int liczba)
{
    vector<int> czerwony = { 1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36 };
    if (liczba == 0) {
        return "ZIELONY";
    }
    else if (find(czerwony.begin(), czerwony.end(), liczba) != czerwony.end()) {
        return "CZERWONY";
    }
    else {
        return "CZARNY";
    }
}
Pieniadze MinStawka(string typ) {
    if (typ == "A1" or typ == "A2" or typ == "A3") {
        return 15;
    }
    return 10;
}
string RodzajZakladu(string typ) {
    if (typ == "1") {
        return "B1";
    }
    else if (typ == "2") {
        return "A1";
    }
    else if (typ == "3") {
        return "A2";
    }
    else if (typ == "4") {
        return "A3";
    }
    else if (typ == "5") {
        return "B2";
    }
    else if (typ == "6") {
        return "B3";
    }
    else if (typ == "7") {
        return "B4";
    }
    else if (typ == "8") {
        return "B5";
    }
    else if (typ == "9") {
        return "B6";
    }
	else if (typ == "10") {
		return "B7";
	}
    return "";
}
int Kolumna(int liczba) {
    vector<int> kolumna3 = { 1, 4, 7, 10, 13, 16, 19, 22, 25, 28, 31, 34 };
    vector<int> kolumna2 = { 2, 5, 8, 11, 14, 17, 20, 23, 26, 29, 32, 35 };
    vector<int> kolumna1 = { 3, 6, 9, 12, 15, 18, 21, 24, 27, 30, 33, 36 };
    if (liczba == 0)
    {
        return 0;
    }
    if (find(kolumna1.begin(), kolumna1.end(), liczba) != kolumna1.end()) {
        return 1;
    }
    else if (find(kolumna2.begin(), kolumna2.end(), liczba) != kolumna2.end()) {
        return 2;
    }
    else {
        return 3;
    }
}
int Tuzin(int liczba) {
    if (liczba >= 1 and liczba <= 12) {
        return 1;
    }
    else if (liczba >= 13 and liczba <= 24) {
        return 2;
    }
    else if (liczba >= 25 and liczba <= 36) {
        return 3;
    }
    return 0;
}
vector<string> Corner(int liczba) {
    vector <vector<int>> cornery = { { 1, 2, 4, 5 },
        { 2, 3, 5, 6 },
        { 4, 5, 7, 8 },
        { 5, 6, 8, 9 },
        { 7, 8, 10, 11 },
        { 8, 9, 11, 12 },
        { 10, 11, 13, 14 },
        { 11, 12, 14, 15 },
        { 13, 14, 16, 17 },
        { 14, 15, 17, 18 },
        { 16, 17, 19, 20 },
        { 17, 18, 20, 21 },
        { 19, 20, 22, 23 },
        { 20, 21, 23, 24 },
        { 22, 23, 25, 26 },
        { 23, 24, 26, 27 },
        { 25 ,26 ,28 ,29 },
        { 26 ,27 ,29 ,30 },
        { 28 ,29 ,31 ,32 },
        { 29 ,30 ,32 ,33 },
        { 31 ,32 ,34 ,35 },
        { 32 ,33 ,35 ,36 }, };
    vector<string> trafione;
    int rozmiar = static_cast<int>(cornery.size());
    for (int i = 0; i < rozmiar; i++) {
        if (find(cornery[i].begin(), cornery[i].end(), liczba) != cornery[i].end()) {
            trafione.push_back("c" + to_string(i + 1));
        }
    }
    return trafione;

}
int Street(int liczba) {
    if (liczba < 1 || liczba > 36) {
        return 0;
    }
    return (liczba - 1) / 3 + 1; // Zwraca numer rzędu od 1 (dla 1-3) do 12 (dla 34-36)
}
bool SixLine(int pierwsza, int wylosowana) {
    if (wylosowana < 1 || wylosowana > 36) {
        return false;
    }

    if (pierwsza < 1 || pierwsza > 31 || pierwsza % 3 != 1) {
        return false;
    }
    return (wylosowana >= pierwsza && wylosowana <= pierwsza + 5);
}
void banerKolor()
{
    const string SZARY_POLE = "\033[38;2;125;125;125m";

    cout << BOLD << YELLOW << "  ==============  W Y B I E R Z   K O L O R   Z A K Ł A D U  ==============" << RESET << "\n\n";

    cout << RED << BOLD;
    cout << R"(         .-----------.          )" << SZARY_POLE << R"(          .-----------.        )" << '\n';
    cout << RED << R"(         |   [ 1 ]   |          )" << SZARY_POLE << R"(          |   [ 2 ]   |        )" << '\n';
    cout << RED << R"(         |   _   _   |          )" << SZARY_POLE << R"(          |     ^     |        )" << '\n';
    cout << RED << R"(         |  ( \_/ )  |          )" << SZARY_POLE << R"(          |   /   \   |        )" << '\n';
    cout << RED << R"(         |   \   /   |          )" << SZARY_POLE << R"(          |  (___ _)  |        )" << '\n';
    cout << RED << R"(         |    \_/    |          )" << SZARY_POLE << R"(          |    _|_    |        )" << '\n';
    cout << RED << R"(         |  CZERWONY |          )" << SZARY_POLE << R"(          |   CZARNY  |        )" << '\n';
    cout << RED << R"(         '-----------'          )" << SZARY_POLE << R"(          '-----------'        )" << '\n';
    cout << RESET << '\n';
}
void banerParzyste()
{
    cout << BOLD << YELLOW << "  ==========  P A R Z Y S T E   /   N I E P A R Z Y S T E  ==========" << RESET << "\n\n";

    cout << CYAN << BOLD;
    cout << R"(         .-----------.          )" << MAGENTA << R"(          .-----------.        )" << '\n';
    cout << CYAN << R"(         |   [ 1 ]   |          )" << MAGENTA << R"(          |   [ 2 ]   |        )" << '\n';
    cout << CYAN << R"(         |     ^     |          )" << MAGENTA << R"(          |     _     |        )" << '\n';
    cout << CYAN << R"(         |    / \    |          )" << MAGENTA << R"(          |    (_)    |        )" << '\n';
    cout << CYAN << R"(         |   <   >   |          )" << MAGENTA << R"(          |   (_ _)   |        )" << '\n';
    cout << CYAN << R"(         |    \ /    |          )" << MAGENTA << R"(          |    _|_    |        )" << '\n';
    cout << CYAN << R"(         | PARZYSTE  |          )" << MAGENTA << R"(          |NIEPARZYSTE|        )" << '\n';
    cout << CYAN << R"(         '-----------'          )" << MAGENTA << R"(          '-----------'        )" << '\n';
    cout << RESET << '\n';
}
void banerPolowy()
{
    cout << BOLD << YELLOW << "  ==============  W Y B I E R Z   P O Ł O W E   S T O Ł U  ==============" << RESET << "\n\n";

    cout << GREEN << BOLD;
    cout << R"(         .-----------.          )" << CYAN << R"(          .-----------.        )" << '\n';
    cout << GREEN << R"(         |   [ 1 ]   |          )" << CYAN << R"(          |   [ 2 ]   |        )" << '\n';
    cout << GREEN << R"(         |  NISKIE   |          )" << CYAN << R"(          |  WYSOKIE  |        )" << '\n';
    cout << GREEN << R"(         |           |          )" << CYAN << R"(          |           |        )" << '\n';
    cout << GREEN << R"(         |  1  -  18 |          )" << CYAN << R"(          | 19  -  36 |        )" << '\n';
    cout << GREEN << R"(         |           |          )" << CYAN << R"(          |           |        )" << '\n';
    cout << GREEN << R"(         |  [ 1:1 ]  |          )" << CYAN << R"(          |  [ 1:1 ]  |        )" << '\n';
    cout << GREEN << R"(         '-----------'          )" << CYAN << R"(          '-----------'        )" << '\n';
    cout << RESET << '\n';
}
void banerTuzinyKolumny()
{
    cout << BOLD << YELLOW << "  ============  W Y B I E R Z   T U Z I N   L U B   K O L U M N Ę  ============" << RESET << "\n\n";

    cout << CYAN << BOLD;
    cout << R"(     .-----------.           .-----------.           .-----------.     )" << '\n';
    cout << R"(     |   [ 1 ]   |           |   [ 2 ]   |           |   [ 3 ]   |     )" << '\n';
    cout << R"(     |  TUZIN 1  |           |  TUZIN 2  |           |  TUZIN 3  |     )" << '\n';
    cout << R"(     |  1  -  12 |           | 13  -  24 |           | 25  -  36 |     )" << '\n';
    cout << R"(     |  [ 2:1 ]  |           |  [ 2:1 ]  |           |  [ 2:1 ]  |     )" << '\n';
    cout << R"(     '-----------'           '-----------'           '-----------'     )" << '\n';

    cout << MAGENTA << BOLD;
    cout << R"(     .-----------.           .-----------.           .-----------.     )" << '\n';
    cout << R"(     |   [ 4 ]   |           |   [ 5 ]   |           |   [ 6 ]   |     )" << '\n';
    cout << R"(     | KOLUMNA 1 |           | KOLUMNA 2 |           | KOLUMNA 3 |     )" << '\n';
    cout << R"(     | 3, 6...36 |           | 2, 5...35 |           | 1, 4...34 |     )" << '\n';
    cout << R"(     |  [ 2:1 ]  |           |  [ 2:1 ]  |           |  [ 2:1 ]  |     )" << '\n';
    cout << R"(     '-----------'           '-----------'           '-----------'     )" << '\n';
    cout << RESET << '\n';
}
void banerCorner()
{
    cout << BOLD << YELLOW << "  ==============  O B S T A W   C O R N E R   ( 4   L I C Z B Y )  ==============" << RESET << "\n\n";

    cout << MAGENTA << BOLD;
    cout << R"(       .-------------------.                                           )" << '\n';
    cout << R"(       |  C O R N E R      |   [ 8:1 ]  -  4 sasiadujace pola          )" << '\n';
    cout << R"(       |    2  |  5        |   Znajdz punkt przeciecia (c1 - c22)      )" << '\n';
    cout << R"(       |   ---c1---        |   na planszy ponizej i wpisz sam numer    )" << '\n';
    cout << R"(       |    1  |  4        |   (np. dla c1 wpisz: 1)                   )" << '\n';
    cout << R"(       '-------------------'                                           )" << '\n';
    cout << RESET << '\n';
}
void banerStreet()
{
    cout << BOLD << YELLOW << "  ==============  O B S T A W   S T R E E T   ( 3   L I C Z B Y )  ==============" << RESET << "\n\n";

    cout << CYAN << BOLD;
    cout << R"(                 .-------.   .-------.   .-------.                     )" << '\n';
    cout << R"(                 | [ 1 ] |   | [ 2 ] |   | [ 3 ] |   * Cały rząd (3)   )" << '\n';
    cout << R"(                 |  DÓŁ  |   | ŚRODEK|   |  GÓRA |   * Podaj 1. liczbę )" << '\n';
    cout << R"(                 | np. 1 |   | np. 2 |   | np. 3 |   * Wygrana: [11:1] )" << '\n';
    cout << R"(                 '-------'   '-------'   '-------'                     )" << '\n';
    cout << RESET << '\n';
}
void banerSixLine()
{
    cout << BOLD << YELLOW << "  ============  O B S T A W   S I X   L I N E   ( 6   L I C Z B )  ============" << RESET << "\n\n";

    cout << MAGENTA << BOLD;
    cout << R"(                 .-------.-------.                                     )" << '\n';
    cout << R"(                 |  [3]  |  [6]  |     * Dwa sąsiednie rzędy           )" << '\n';
    cout << R"(                 +-------+-------+     * Podaj lewą dolną liczbę       )" << '\n';
    cout << R"(                 |  [2]  |  [5]  |       (np. dla 1..6 wpisz: 1)       )" << '\n';
    cout << R"(                 +-------+-------+     * Wygrana: [ 5:1 ]              )" << '\n';
    cout << R"(                 |  [1]  )" << YELLOW << "()" << MAGENTA << R"( [4]  |                                     )" << '\n';
    cout << R"(                 '-------'-------'                                     )" << '\n';
    cout << RESET << '\n';
}
void banerPary(bool czyAmerykanska)
{
    string zakres;
    if (czyAmerykanska) {
        zakres = "0, 00, 1-36 ";
    }
    else {
        zakres = "0 - 36      ";
    }

    cout << BOLD << YELLOW << "  ===============  O B S T A W   P A R Ę   ( 2   L I C Z B Y )  ===============" << RESET << "\n\n";

    cout << CYAN << BOLD;
    cout << R"(                 .---------.   .---------.                             )" << '\n';
    cout << R"(                 |  [ 1 ]  |   |  [ 2 ]  |      * Dwie sąsiadujące     )" << '\n';
    cout << R"(                 |        .-)" << YELLOW << "( )" << CYAN << R"(-.        |      * Zakres: )" << zakres << '\n';
    cout << R"(                 |  PIERW. '-+-'  DRUGA  |      * Wygrana: [ 17:1 ]    )" << '\n';
    cout << R"(                 '---------'   '---------'                             )" << '\n';
    cout << RESET << '\n';
}
//Wstawki z części amerykańskiej - potrzebne do funkcji wspólnych
bool PiatkaAmeryka(int WylosowanaLiczba) {
    vector<int> piatka = { 0, 1, 2, 3, 37 };
    if (find(piatka.begin(), piatka.end(), WylosowanaLiczba) != piatka.end()) {
        return true;
    }
    else {
        return false;
    }
}
bool CzyPoprawnaParaAmeryka(int a, int b) {
    if (a > b) {
        swap(a, b);
    }
    vector<pair<int, int>> poprawnePary = {
        { 0, 1 },{ 0, 2 },{ 0, 37 },{ 2, 37 },{ 3, 37 },
        { 1, 2 },{ 2, 3 },{ 1, 4 },{ 2, 5 },{ 3, 6 },
        { 4, 5 },{ 5, 6 },{ 4, 7 },{ 5, 8 },{ 6, 9 },
        { 7, 8 },{ 8, 9 },{ 7, 10 },{ 8, 11 },{ 9, 12 },
        { 10, 11 },{ 11, 12 },{ 10, 13 },{ 11, 14 },{ 12, 15 },
        { 13, 14 },{ 14, 15 },{ 13, 16 },{ 14, 17 },{ 15, 18 },
        { 16, 17 },{ 17, 18 },{ 16, 19 },{ 17, 20 },{ 18, 21 },
        { 19, 20 },{ 20, 21 },{ 19, 22 },{ 20, 23 },{ 21, 24 },
        { 22, 23 },{ 23, 24 },{ 22, 25 },{ 23, 26 },{ 24, 27 },
        { 25, 26 },{ 26, 27 },{ 25, 28 },{ 26, 29 },{ 27, 30 },
        { 28, 29 },{ 29, 30 },{ 28, 31 },{ 29, 32 },{ 30, 33 },
        { 31, 32 },{ 32, 33 },{ 31, 34 },{ 32, 35 },{ 33, 36 },
        { 34, 35 },{ 35, 36 }
    };
    return find(poprawnePary.begin(), poprawnePary.end(), make_pair(a, b)) != poprawnePary.end();
}
bool ParaAmeryka(int wylosowana, int a, int b) {
    if (!CzyPoprawnaParaAmeryka(a, b)) {
        return false;
    }
    return (wylosowana == a || wylosowana == b);
}
bool Wygrana(int WylosowanaLiczba, pair<int, int> Wybor, string typ) {
    int PodanaLiczba = Wybor.first;
    if (typ == "A1") {
        string wybranyKolor;
        if (PodanaLiczba == 1) {
            wybranyKolor = "CZERWONY";
        }
        else {
            wybranyKolor = "CZARNY";
        }
        if (WylosowanyKolor(WylosowanaLiczba) == wybranyKolor and WylosowanaLiczba != 0 and WylosowanaLiczba != 37) {
            return true;
        }
        else {
            return false;
        }
    }
    if (typ == "A2") {
        if (WylosowanaLiczba % 2 != PodanaLiczba % 2 and WylosowanaLiczba != 0 and WylosowanaLiczba != 37) {
            return true;
        }
        else {
            return false;
        }
    }
    if (typ == "A3") {
        if (((WylosowanaLiczba <= 18 and PodanaLiczba == 1) or (WylosowanaLiczba >= 19 and WylosowanaLiczba <= 36 and PodanaLiczba == 2)) && WylosowanaLiczba != 0) {
            return true;
        }
        else {
            return false;
        }
    }
    if (typ == "B5")
    {
        if (Street(PodanaLiczba) == Street(WylosowanaLiczba) && WylosowanaLiczba != 0) {
            return true;
        }
        else {
            return false;
        }
    }
    if (typ == "B1") {
        if (WylosowanaLiczba == PodanaLiczba) {
            return true;
        }
        else {
            return false;
        }
    }
    if (typ == "B2") {
        if (PodanaLiczba >= 1 and PodanaLiczba <= 3) {
            if (Tuzin(WylosowanaLiczba) == PodanaLiczba) {
                return true;
            }
            else {
                return false;
            }
        }
        else if (PodanaLiczba >= 4 and PodanaLiczba <= 6) {
            if (Kolumna(WylosowanaLiczba) == PodanaLiczba - 3) {
                return true;
            }
            else {
                return false;
            }
        }
        else {
            return false;
        }
    }
    if (typ == "B3") {
        string trafione = "c" + to_string(PodanaLiczba);
        vector<string> trafioneCornery = Corner(WylosowanaLiczba);
        if (find(trafioneCornery.begin(), trafioneCornery.end(), trafione) != trafioneCornery.end()) {
            return true;
        }
        else {
            return false;
        }
    }
    if (typ == "B4") {
        return ParaAmeryka(WylosowanaLiczba, Wybor.first, Wybor.second);
    }
    if (typ == "B6") {
        if (WylosowanaLiczba < 1 || WylosowanaLiczba > 36) {
            return false;
        }

        if (PodanaLiczba < 1 || PodanaLiczba > 31 || PodanaLiczba % 3 != 1) {
            return false;
        }
        return (WylosowanaLiczba >= PodanaLiczba && WylosowanaLiczba <= PodanaLiczba + 5);
    }
	if (typ == "B7") {
		return PiatkaAmeryka(WylosowanaLiczba);
	}
    return false;
}

//Część Europejska
void PlanszaEuropa()
{
    cout << RESET;
    cout << BRAZOWY << "    /-------------------------------------------------------------------------------------+" << RESET << endl;
    cout << BRAZOWY << "   /  |" << RED << "   3  " << BRAZOWY << "|" << SZARY << "   6  " << BRAZOWY << "|" << RED << "   9  " << BRAZOWY << "|" << RED << "  12  " << BRAZOWY << "|" << SZARY << "  15  " << BRAZOWY << "|" << RED << "  18  " << BRAZOWY << "|" << RED << "  21  " << BRAZOWY << "|" << SZARY << "  24  " << BRAZOWY << "|" << RED << "  27  " << BRAZOWY << "|" << RED << "  30  " << BRAZOWY << "|" << SZARY << "  33  " << BRAZOWY << "|" << RED << "  36  " << BRAZOWY << "|" << RESET << "  Kolumna (1)" << endl;
    cout << BRAZOWY << "  |   |-----c2-----c4-----c6-----c8----c10----c12----c14----c16----c18----c20----c22------|" << RESET << endl;
    cout << BRAZOWY << "  | " << GREEN << "0" << BRAZOWY << " |" << SZARY << "   2  " << BRAZOWY << "|" << RED << "   5  " << BRAZOWY << "|" << SZARY << "   8  " << BRAZOWY << "|" << SZARY << "  11  " << BRAZOWY << "|" << RED << "  14  " << BRAZOWY << "|" << SZARY << "  17  " << BRAZOWY << "|" << SZARY << "  20  " << BRAZOWY << "|" << RED << "  23  " << BRAZOWY << "|" << SZARY << "  26  " << BRAZOWY << "|" << SZARY << "  29  " << BRAZOWY << "|" << RED << "  32  " << BRAZOWY << "|" << SZARY << "  35  " << BRAZOWY << "|" << RESET << "  Kolumna (2)" << endl;
    cout << BRAZOWY << "  |   |-----c1-----c3-----c5-----c7-----c9----c11----c13----c15----c17----c19----c21------|" << RESET << endl;
    cout << BRAZOWY << "   \\  |" << RED << "   1  " << BRAZOWY << "|" << SZARY << "   4  " << BRAZOWY << "|" << RED << "   7  " << BRAZOWY << "|" << SZARY << "  10  " << BRAZOWY << "|" << SZARY << "  13  " << BRAZOWY << "|" << RED << "  16  " << BRAZOWY << "|" << RED << "  19  " << BRAZOWY << "|" << SZARY << "  22  " << BRAZOWY << "|" << RED << "  25  " << BRAZOWY << "|" << SZARY << "  28  " << BRAZOWY << "|" << SZARY << "  31  " << BRAZOWY << "|" << RED << "  34  " << BRAZOWY << "|" << RESET << "  Kolumna (3)" << endl;
    cout << BRAZOWY << "    \\------------------------------------------------------------------------------------+" << RESET << endl;
    cout << BRAZOWY << "      |      " << RESET << "Tuzin (1): 1-12" << BRAZOWY << "      |      " << RESET << "Tuzin (2): 13-24" << BRAZOWY << "     |      " << RESET << "Tuzin (3): 25-36" << BRAZOWY << "     |" << RESET << endl;
    cout << BRAZOWY << "      |   " << RESET << "1 to 18" << BRAZOWY << "   |    " << RESET << "EVEN" << BRAZOWY << "     |     " << RED << " RED " << BRAZOWY << "   |   " << SZARY << " BLACK " << BRAZOWY << "   |      " << RESET << "ODD" << BRAZOWY << "    |   " << RESET << "19 to 36" << BRAZOWY << "  |" << RESET << endl;
    cout << BRAZOWY << "      +-----------------------------------------------------------------------------------+" << RESET << endl;
}
void MenuRuletkaEuropa()
{
    cout << CYAN;
    cout << "   +-------------------------------------------+" << endl;
    cout << "   |  1) Konkretna liczba (0 - 36)      [35:1] |" << endl;
    cout << "   |  2) Kolor (" << RED << "Czerwone" << CYAN << " / " << SZARY << "Czarne" << CYAN << ")      [1:1]  |" << endl;
    cout << "   |  3) Parzyste / Nieparzyste         [1:1]  |" << endl;
    cout << "   |  4) Połowy (1-18 / 19-36)          [1:1]  |" << endl;
    cout << "   |  5) Tuziny (1-12 / 13-24 / 25-36)  [2:1]  |" << endl;
    cout << "   |     lub Kolumny (1, 2 lub 3)       [2:1]  |" << endl;
    cout << "   |  6) Cztery liczby (Corner)         [8:1]  |" << endl;
    cout << "   |  7) Dwie liczby (Pary)             [5:1]  |" << endl;
    cout << "   |  8) Trzy liczby (Street)           [11:1] |" << endl;
    cout << "   |  9) Sześć liczb (Six line)         [5:1]  |" << endl;
    cout << "   +-------------------------------------------+" << endl;
    cout << "Aby zakończyć grę, przy wpisywaniu ilości zakładów wpisz 0." << endl;
    cout << "Zakłady wpisuj w formacie [typ] [stawka]" << endl;
    cout << RESET;
    cout << endl;
}
bool CzyPoprawnaParaEuropa(int a, int b) {
    if (a > b) {
        swap(a, b);
    }
    vector<pair<int, int>> poprawnePary = {
        { 0, 1 },{ 0, 2 },{ 0, 3 },
        { 1, 2 },{ 2, 3 },{ 1, 4 },{ 2, 5 },{ 3, 6 },
        { 4, 5 },{ 5, 6 },{ 4, 7 },{ 5, 8 },{ 6, 9 },
        { 7, 8 },{ 8, 9 },{ 7, 10 },{ 8, 11 },{ 9, 12 },
        { 10, 11 },{ 11, 12 },{ 10, 13 },{ 11, 14 },{ 12, 15 },
        { 13, 14 },{ 14, 15 },{ 13, 16 },{ 14, 17 },{ 15, 18 },
        { 16, 17 },{ 17, 18 },{ 16, 19 },{ 17, 20 },{ 18, 21 },
        { 19, 20 },{ 20, 21 },{ 19, 22 },{ 20, 23 },{ 21, 24 },
        { 22, 23 },{ 23, 24 },{ 22, 25 },{ 23, 26 },{ 24, 27 },
        { 25, 26 },{ 26, 27 },{ 25, 28 },{ 26, 29 },{ 27, 30 },
        { 28, 29 },{ 29, 30 },{ 28, 31 },{ 29, 32 },{ 30, 33 },
        { 31, 32 },{ 32, 33 },{ 31, 34 },{ 32, 35 },{ 33, 36 },
        { 34, 35 },{ 35, 36 }
    };
    return find(poprawnePary.begin(), poprawnePary.end(), make_pair(a, b)) != poprawnePary.end();
}
bool ParaEuropa(int wylosowana, int a, int b) {
    if (!CzyPoprawnaParaEuropa(a, b)) {
        return false;
    }
    return (wylosowana == a || wylosowana == b);
}
void banerLiczbaEuropa()
{
    cout << BOLD << YELLOW << "  =============  O B S T A W   K O N K R E T N Ą   L I C Z B Ę  =============" << RESET << "\n\n";

    cout << YELLOW << BOLD;
    cout << R"(                           .-----------.                           )" << '\n';
    cout << R"(                           |  0  -  36 |                           )" << '\n';
    cout << R"(                           |           |                           )" << '\n';
    cout << R"(                           |   ( ? )   |                           )" << '\n';
    cout << R"(                           |           |                           )" << '\n';
    cout << R"(                           |  [ 35:1 ] |                           )" << '\n';
    cout << R"(                           '-----------'                           )" << '\n';
    cout << RESET << '\n';
}
void animacjaRuletkiEuropa(int wylosowanaLiczba)
{
    vector<int> kolo = {
        0, 32, 15, 19, 4, 21, 2, 25, 17, 34, 6, 27, 13, 36, 11, 30, 8, 23, 10,
        5, 24, 16, 33, 1, 20, 14, 31, 9, 22, 18, 29, 7, 28, 12, 35, 3, 26
    };
    // Szukamy, pod którym indeksem w wektorze 'kolo' znajduje się wylosowana wcześniej liczba
    int indeksDocelowy = 0;
    int rozmiar = static_cast<int>(kolo.size());
    for (int i = 0; i < rozmiar; i++) {
        if (kolo[i] == wylosowanaLiczba) {
            indeksDocelowy = i;
            break;
        }
    }
    int kroki = 38; // Liczba przesunięć (klatek animacji) - ok. 1 pełny obrót koła
    // Cofamy się o 'kroki' pozycji względem wyniku, aby po wykonaniu pętli
    // kulka zatrzymała się dokładnie na 'indeksDocelowy'.
    int aktualnyIndeks = ((indeksDocelowy - kroki) % 37 + 37) % 37; // Podwójne '% 37 + 37' zabezpiecza przed ujemnym wynikiem dzielenia modulo w C++.
    cout << UKRYJ;
    cout << CLEAR;
    cout << "\033[?25l"; // Ukrywamy kursor

    cout << BOLD << YELLOW;
    cout << "  .=========================================================================.\n";
    cout << "  |   *  *  *        K U L K A   W   R U C H U   -   L O S O W A N I E      |\n";
    cout << "  '=========================================================================`\n";
    cout << RESET << '\n';
    // Główna pętla animacji rysująca kolejne klatki przesuwającego się paska
    for (int k = 0; k <= kroki; ++k) {
        cout << "\033[5;1H";

        cout << YELLOW << BOLD << "                                      |                                      \n";
        cout << "                                      v                                      \n" << RESET;
        cout << "        +--------+--------+--------+--------+--------+--------+--------+     \n";
        cout << "        |";

        // Rysujemy 7 sąsiednich okienek: 3 po lewej (-3..-1), środkowe (0) oraz 3 po prawej (1..3)
        for (int offset = -3; offset <= 3; ++offset) {
            // Zawijamy indeks koła (po indeksie 36 wracamy na 0, a przed 0 idziemy na 36)
            int idx = ((aktualnyIndeks + offset) % 37 + 37) % 37;
            int num = kolo[idx];

            string kolor = SZARY;
            if (num == 0) {
                kolor = GREEN;
            }
            else if (WylosowanyKolor(num) == "CZERWONY") {
                kolor = RED;
            }
            // Środkowe pole (offset == 0) podświetlamy przez odwrócenie kolorów tła i tekstu
            string podswietlenie = "";
            if (offset == 0) {
                podswietlenie = ZAMIENKOLORY;
            }
            // Wyrównujemy szerokość pola do 8 znaków (inne spacje dla liczb 1-cyfrowych i 2-cyfrowych)
            string napis = "";
            if (num < 10) {
                napis = "   " + to_string(num) + "   ";
            }
            else {
                napis = "  " + to_string(num) + "   ";
            }
            cout << BOLD << kolor << podswietlenie << napis << RESET << "|";
        }
        cout << "\n        +--------+--------+--------+--------+--------+--------+--------+     \n";
        cout << YELLOW << BOLD << "                                      ^                                      \n";
        cout << "                                      |                                      \n" << RESET;
        // Komunikat pod paskiem zależny od tego, czy to ostatnia klatka animacji
        if (k == kroki) {
            cout << "\n" << BOLD << GREEN << "                     >>> KULKA ZATRZYMALA SIE NA: " << wylosowanaLiczba << " <<<" << RESET << "\n\n";
        }
        else {
            cout << "\n" << DIM << "                         Kulka tanczy, portfel drży...                     " << RESET << "\n\n";
        }

        // Symulacja zwalniania koła
        int pauzaMs = 35;
        if (k > 18) {
            pauzaMs = 65;
        }
        if (k > 26) {
            pauzaMs = 120;
        }
        if (k > 32) {
            pauzaMs = 220;
        }
        if (k > 35) {
            pauzaMs = 360;
        }

        this_thread::sleep_for(chrono::milliseconds(pauzaMs));
        aktualnyIndeks = (aktualnyIndeks + 1) % 37;
    }
    cout << POKAZ;
}
Pieniadze zagrajWRuletkeEuropa(Pieniadze stawka, mt19937_64& generator)
{
    Pieniadze pulaRundy = stawka;
    MenuRuletkaEuropa();
    cout << "Twój aktualny bilans to: $" << pulaRundy << endl;
    cout << "Ile zakładów chcesz postawic? (LIMIT: 5 zakładów na rundę)" << endl;
    int il_zakladow;
    cout << "Ilość zakładów: ";
    cin >> il_zakladow;
    cin.ignore(1000, '\n'); 
    while (cin.fail() or il_zakladow > 5 or il_zakladow < 0) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Błędna ilość zakładów. Wprowadź liczbę od 0 do 5: ";
        cin >> il_zakladow;
    }
    if (il_zakladow == 0) {
        throw PowrotDoMenu{};
    }
    vector<string> typy_zakladow = { "A1", "A2", "A3", "B1", "B2", "B3", "B4", "B5", "B6" };
	vector<string> typy_zakladow_spr;
	vector<pair<int, int>> wybory(il_zakladow);
    vector<pair<string, Pieniadze>> zaklady(il_zakladow);
    cout << "Wprowadź swoje zakłady w formacie: [typ zakładu (1-9)] [stawka]" << endl;
    for (int i = 0; i < il_zakladow; ++i) {
        cout << CLEAR;
        MenuRuletkaEuropa();
        cout << "Zakład " << (i + 1) << ": ";
        string typ;
        Pieniadze kwota;
        cin >> typ >> kwota;
        bool duplikat = true;
        while (duplikat) {
            duplikat = false;
            if (typ == "2" and find(typy_zakladow_spr.begin(), typy_zakladow_spr.end(), "Kolor") != typy_zakladow_spr.end()) {
                duplikat = true;
            }
            if (typ == "3" and find(typy_zakladow_spr.begin(), typy_zakladow_spr.end(), "Parzystość") != typy_zakladow_spr.end()) {
                duplikat = true;
            }
            if (duplikat) {
                cout << "Juz obstawiles ten zaklad w tej rundzie! Podaj inny [typ] [stawka]: ";
                cin.clear();
                cin.ignore(10000, '\n');
                cin >> typ >> kwota;
            }
        }
        while (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Błędny format! Podaj ponownie [typ zakładu] [stawka]: ";
            cin >> typ >> kwota;
        }
        typ = RodzajZakladu(typ);
        while (cin.fail() or typ == "" or kwota > pulaRundy or kwota < MinStawka(typ)) {
            cin.clear();
            cin.ignore(10000, '\n');
            if (typ == "") {
                cout << "Nieznany typ zakładu! Wybierz numer od 1 do 9 oraz kwotę: ";
            }
            else if (kwota > pulaRundy) {
                cout << "Nie masz tyle w puli rundy (pozostało: $" << pulaRundy << "). Podaj ponownie [typ] [kwota]: ";
            }
            else if (kwota < MinStawka(typ)) {
                cout << "Minimalna kwota dla tego zakładu to $" << MinStawka(typ) << ". Podaj ponownie [typ] [kwota]: ";
            }
            else {
                cout << "Błędne dane! Podaj ponownie [typ (1-9)] [kwota]: ";
            }
            cin >> typ >> kwota;
            typ = RodzajZakladu(typ);
        }
        while (kwota < MinStawka(typ)) {
            cout << "Stawka jest zbyt niska. Minimalna stawka dla tego zakładu to: " << MinStawka(typ) << endl;
            cout << "Podaj ponownie stawkę: " << endl;
            cin >> kwota;
        }
        zaklady[i] = make_pair(typ, kwota);
        pulaRundy = odejmij(pulaRundy, kwota);
        cout << "Świetny wybór! W przypadku wygranej, poza tym co postawiłeś/aś, otrzymasz dodatkowo aż $" << Mnoznik(typ, kwota) << endl;
        cout << "Podaj proszę gdzie chcesz postawić zakład " << endl;
        cout << CLEAR;
        if (typ == "A1") {
			typy_zakladow_spr.push_back("Kolor");
            banerKolor();
            cout << "Dla koloru (Czerwony = 1, Czarny = 2): ";
            cin >> wybory[i].first;
            while (cin.fail() or (wybory[i].first != 1 and wybory[i].first != 2)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i].first;
            }
        }
        if (typ == "A2") {
            typy_zakladow_spr.push_back("Parzystość");
            banerParzyste();
            cout << "Dla parzystości (Parzyste = 1, Nieparzyste = 2): ";
            cin >> wybory[i].first;
            while (cin.fail() or (wybory[i].first != 1 and wybory[i].first != 2)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i].first;
            }
        }
        if (typ == "A3") {
            typy_zakladow_spr.push_back("Połowy");
            banerPolowy();
            cout << "Dla przedziału ([1-18] = 1, [19-36] = 2): ";
            cin >> wybory[i].first;
            while (cin.fail() or (wybory[i].first != 1 and wybory[i].first != 2)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i].first;
            }
        }
        if (typ == "B1") {
            typy_zakladow_spr.push_back("Konkretna Liczba");
            banerLiczbaEuropa();
            cout << "Podaj konkretną liczbę: ";
            cin >> wybory[i].first;
            while (cin.fail() or wybory[i].first < 0 or wybory[i].first > 36) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i].first;
            }
        }
        if (typ == "B2") {
            typy_zakladow_spr.push_back("Tuzin/Kolumna");
            banerTuzinyKolumny();
            cout << "Podaj odpowiednio 1 - Tuzin (1), 2 - Tuzin (2), 3 - Tuzin (3), 4 - Kolumna (1), 5 - Kolumna (2), 6 - Kolumna (3): ";
            cin >> wybory[i].first;
            while (cin.fail() or wybory[i].first < 1 or wybory[i].first > 6) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i].first;
            }
        }
        if (typ == "B3") {
            typy_zakladow_spr.push_back("Corner");
            banerCorner();
            PlanszaEuropa();
            cout << "Dla Cornerów podaj odpowiedni numer z przedziału (1-22): ";
            cin >> wybory[i].first;
            while (cin.fail() or wybory[i].first < 1 or wybory[i].first > 22) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać samą liczbę z przedziału 1-22: ";
                cin >> wybory[i].first;
            }
        }
        if (typ == "B4") {
            typy_zakladow_spr.push_back("Para");
            banerPary(false);
            PlanszaEuropa();
            cout << "Dla Pary podaj dwie sąsiadujące liczby z planszy (oddzielone spacją): ";
            cin >> wybory[i].first >> wybory[i].second;
            while (cin.fail() or !CzyPoprawnaParaEuropa(wybory[i].first, wybory[i].second)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Te liczby nie tworza poprawnej pary na stole! Sprobuj ponownie (np. 1 2 lub 1 4): ";
                cin >> wybory[i].first >> wybory[i].second;
            }
        }

        if (typ == "B5") {
            typy_zakladow_spr.push_back("Street");
            banerStreet();
            PlanszaEuropa();
            cout << "Dla Street podaj pierwsza liczbe z rzedu (1, 4, 7, 10, 13, 16, 19, 22, 25, 28, 31, 34): ";
            cin >> wybory[i].first;
            while (cin.fail() or wybory[i].first < 1 or wybory[i].first > 34 or wybory[i].first % 3 != 1) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybor. Podaj liczbe z poczatku rzedu (1-34): ";
                cin >> wybory[i].first;
            }
        }
        if (typ == "B6") {
            typy_zakladow_spr.push_back("SixLine");
            banerSixLine();
            PlanszaEuropa();
            cout << "Dla Six Line podaj pierwsza liczbe z dwoch rzedow (1, 4, 7, 10, 13, 16, 19, 22, 25, 28, 31)" << endl;
            cin >> wybory[i].first;
            while (cin.fail() or wybory[i].first < 1 or wybory[i].first > 31 or wybory[i].first % 3 != 1) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybor. Podaj liczbe z poczatku Six Line: ";
                cin >> wybory[i].first;
            }
        }
    }
    cin.ignore(10000, '\n'); //Czyszczenie znaku nowej linii z bufora cin przed powrotem do main()
    cout << "Koniec zakładów, dziękuję! Oto podsumowanie Twoich zakładów:" << endl;
    for (int i = 0; i < il_zakladow; i++) {
		cout << typy_zakladow_spr[i] << " - " << zaklady[i].first << " - $" << zaklady[i].second << endl;
    }
    this_thread::sleep_for(chrono::milliseconds(2400));

    int liczba = losuj(generator, 0, 36);
    animacjaRuletkiEuropa(liczba);
    Pieniadze wygrana = 0;
    for (int i = 0; i < il_zakladow; ++i) {
        if (Wygrana(liczba, wybory[i], zaklady[i].first)) {
            Pieniadze wygrana_zaklad = zaklady[i].second + Mnoznik(zaklady[i].first, zaklady[i].second);
            cout << BOLD << GREEN << "Zakład " << (i + 1) << " wygrał! Otrzymujesz: $" << Mnoznik(zaklady[i].first, zaklady[i].second) << endl;
            cout << RESET;
            wygrana += wygrana_zaklad;
        }
        else {
            cout << "Zakład " << (i + 1) << " przegrał." << endl;
        }
    }
    cout << endl;
    cout << "Łączna wygrana: $" << wygrana << endl;
    if (wygrana == 0) {
        cout << "Niestety, tym razem nie udało się wygrać. Spróbuj ponownie!" << endl;
    }
    else {
        pulaRundy = dodaj(pulaRundy, wygrana);
        cout << "Gratulacje! Twój nowy bilans to: $" << pulaRundy << endl;
    }
    return pulaRundy;
}

//Część amerykańska
void PlanszaAmeryka()
{
    cout << RESET;
    cout << BRAZOWY << "    /-------------------------------------------------------------------------------------+" << RESET << endl;
    cout << BRAZOWY << "   /   |" << RED << "   3  " << BRAZOWY << "|" << SZARY << "   6  " << BRAZOWY << "|" << RED << "   9  " << BRAZOWY << "|" << RED << "  12  " << BRAZOWY << "|" << SZARY << "  15  " << BRAZOWY << "|" << RED << "  18  " << BRAZOWY << "|" << RED << "  21  " << BRAZOWY << "|" << SZARY << "  24  " << BRAZOWY << "|" << RED << "  27  " << BRAZOWY << "|" << RED << "  30  " << BRAZOWY << "|" << SZARY << "  33  " << BRAZOWY << "|" << RED << "  36  " << BRAZOWY << "|" << RESET << "  Kolumna (1)" << endl;
    cout << BRAZOWY << "  | " << GREEN << "00" << BRAZOWY << " |-----c2-----c4-----c6-----c8----c10----c12----c14----c16----c18----c20----c22------|" << RESET << endl;
    cout << BRAZOWY << "  |----|" << SZARY << "   2  " << BRAZOWY << "|" << RED << "   5  " << BRAZOWY << "|" << SZARY << "   8  " << BRAZOWY << "|" << SZARY << "  11  " << BRAZOWY << "|" << RED << "  14  " << BRAZOWY << "|" << SZARY << "  17  " << BRAZOWY << "|" << SZARY << "  20  " << BRAZOWY << "|" << RED << "  23  " << BRAZOWY << "|" << SZARY << "  26  " << BRAZOWY << "|" << SZARY << "  29  " << BRAZOWY << "|" << RED << "  32  " << BRAZOWY << "|" << SZARY << "  35  " << BRAZOWY << "|" << RESET << "  Kolumna (2)" << endl;
    cout << BRAZOWY << "  | " << GREEN << "0 " << BRAZOWY << " |-----c1-----c3-----c5-----c7-----c9----c11----c13----c15----c17----c19----c21------|" << RESET << endl;
    cout << BRAZOWY << "   \\   |" << RED << "   1  " << BRAZOWY << "|" << SZARY << "   4  " << BRAZOWY << "|" << RED << "   7  " << BRAZOWY << "|" << SZARY << "  10  " << BRAZOWY << "|" << SZARY << "  13  " << BRAZOWY << "|" << RED << "  16  " << BRAZOWY << "|" << RED << "  19  " << BRAZOWY << "|" << SZARY << "  22  " << BRAZOWY << "|" << RED << "  25  " << BRAZOWY << "|" << SZARY << "  28  " << BRAZOWY << "|" << SZARY << "  31  " << BRAZOWY << "|" << RED << "  34  " << BRAZOWY << "|" << RESET << "  Kolumna (3)" << endl;
    cout << BRAZOWY << "    \\-------------------------------------------------------------------------------------+" << RESET << endl;
    cout << BRAZOWY << "       |      " << RESET << "Tuzin (1): 1-12" << BRAZOWY << "      |      " << RESET << "Tuzin (2): 13-24" << BRAZOWY << "     |      " << RESET << "Tuzin (3): 25-36" << BRAZOWY << "     |" << RESET << endl;
    cout << BRAZOWY << "       |   " << RESET << "1 to 18" << BRAZOWY << "   |    " << RESET << "EVEN" << BRAZOWY << "     |     " << RED << " RED " << BRAZOWY << "   |   " << SZARY << " BLACK " << BRAZOWY << "   |      " << RESET << "ODD" << BRAZOWY << "    |   " << RESET << "19 to 36" << BRAZOWY << "  |" << RESET << endl;
    cout << BRAZOWY << "       +------------------------------------------------------------------------------------+" << RESET << endl;
}
string WylosowanyKolorAmeryka(string liczba){
    vector<string> czerwony = { "1", "3", "5", "7", "9", "12", "14", "16", "18", "19", "21", "23", "25", "27", "30", "32", "34", "36" };
    if (liczba == "0" or liczba == "00") {
        return "ZIELONY";
    }
    else if (find(czerwony.begin(), czerwony.end(), liczba) != czerwony.end()) {
        return "CZERWONY";
    }
    else {
        return "CZARNY";
    }
}
void MenuRuletkaAmeryka()
{
    cout << CYAN;
    cout << "   +-------------------------------------------+" << endl;
    cout << "   |  1) Konkretna liczba (0 - 36)      [35:1] |" << endl;
    cout << "   |  2) Kolor (" << RED << "Czerwone" << CYAN << " / " << SZARY << "Czarne" << CYAN << ")      [1:1]  |" << endl;
    cout << "   |  3) Parzyste / Nieparzyste         [1:1]  |" << endl;
    cout << "   |  4) Połowy (1-18 / 19-36)          [1:1]  |" << endl;
    cout << "   |  5) Tuziny (1-12 / 13-24 / 25-36)  [2:1]  |" << endl;
    cout << "   |     lub Kolumny (1, 2 lub 3)       [2:1]  |" << endl;
    cout << "   |  6) Cztery liczby (Corner)         [8:1]  |" << endl;
    cout << "   |  7) Dwie liczby (Pary)             [5:1]  |" << endl;
    cout << "   |  8) Trzy liczby (Street)           [11:1] |" << endl;
    cout << "   |  9) Sześć liczb (Six line)         [5:1]  |" << endl;
    cout << "   |  10) Top Line (0, 00, 1, 2, 3)     [6:1]  |" << endl;
    cout << "   +-------------------------------------------+" << endl;
    cout << "Aby zakończyć grę, przy wpisywaniu ilości zakładów wpisz 0." << endl;
    cout << "Zakłady wpisuj w formacie [typ] [stawka]" << endl;
    cout << RESET;
    cout << endl;
}
void banerLiczbaAmeryka()
{
    cout << BOLD << YELLOW << "  =============  O B S T A W   K O N K R E T N Ą   L I C Z B Ę  =============" << RESET << "\n\n";

    cout << YELLOW << BOLD;
    cout << R"(                           .-----------.                           )" << '\n';
    cout << R"(                           | 0 - 36, 00|                           )" << '\n';
    cout << R"(                           |           |                           )" << '\n';
    cout << R"(                           |   ( ? )   |                           )" << '\n';
    cout << R"(                           |           |                           )" << '\n';
    cout << R"(                           |  [ 35:1 ] |                           )" << '\n';
    cout << R"(                           '-----------'                           )" << '\n';
    cout << RESET << '\n';
}
void banerTopLine()
{
    cout << BOLD << YELLOW << "  ============  O B S T A W   T O P   L I N E   ( 5   L I C Z B )  ============" << RESET << "\n\n";

    cout << GREEN << BOLD;
    cout << R"(                 .-----.-----.                                         )" << '\n';
    cout << R"(                 |  00 |  3  |     * Pięć pierwszych liczb             )" << '\n';
    cout << R"(                 |     +-----+     * Obejmuje: 0, 00, 1, 2, 3          )" << '\n';
    cout << R"(                 |     |  2  |     * Wygrana: [ 6:1 ]                  )" << '\n';
    cout << R"(                 |  0  +-----+                                         )" << '\n';
    cout << R"(                 |     |  1  |                                         )" << '\n';
    cout << R"(                 '-----'-----'                                         )" << '\n';
    cout << RESET << '\n';
}
void animacjaRuletkiAmeryka(int wylosowanaLiczba)
{
    vector<int> kolo = {
        0, 28, 9, 26, 30, 11, 7, 20, 32, 17, 5, 22, 34, 15, 3, 24, 36, 13, 1,
        37, 27, 10, 25, 29, 12, 8, 19, 31, 18, 6, 21, 33, 16, 4, 23, 35, 14, 2
    };
    // Szukamy, pod którym indeksem w wektorze 'kolo' znajduje się wylosowana wcześniej liczba
    int indeksDocelowy = 0;
    int rozmiar = static_cast<int>(kolo.size());
    for (int i = 0; i < rozmiar; i++) {
        if (kolo[i] == wylosowanaLiczba) {
            indeksDocelowy = i;
            break;
        }
    }
    int kroki = 39; // Liczba przesunięć (klatek animacji) - ok. 1 pełny obrót koła
    // Cofamy się o 'kroki' pozycji względem wyniku, aby po wykonaniu pętli
    // kulka zatrzymała się dokładnie na 'indeksDocelowy'.
    int aktualnyIndeks = ((indeksDocelowy - kroki) % 38 + 38) % 38; // Podwójne '% 38 + 38' zabezpiecza przed ujemnym wynikiem dzielenia modulo w C++.
    cout << UKRYJ;
    cout << CLEAR;
    cout << "\033[?25l"; // Ukrywamy kursor

    cout << BOLD << YELLOW;
    cout << "  .=========================================================================.\n";
    cout << "  |   *  *  *        K U L K A   W   R U C H U   -   L O S O W A N I E      |\n";
    cout << "  '=========================================================================`\n";
    cout << RESET << '\n';
    // Główna pętla animacji rysująca kolejne klatki przesuwającego się paska
    for (int k = 0; k <= kroki; ++k) {
        cout << "\033[5;1H";

        cout << YELLOW << BOLD << "                                      |                                      \n";
        cout << "                                      v                                      \n" << RESET;
        cout << "        +--------+--------+--------+--------+--------+--------+--------+     \n";
        cout << "        |";

        // Rysujemy 7 sąsiednich okienek: 3 po lewej (-3..-1), środkowe (0) oraz 3 po prawej (1..3)
        for (int offset = -3; offset <= 3; ++offset) {
            // Zawijamy indeks koła (po indeksie 37 wracamy na 0, a przed 0 idziemy na 37)
            int idx = ((aktualnyIndeks + offset) % 38 + 38) % 38;
            int num = kolo[idx];

            string kolor = SZARY;
            if (num == 0 || num == 37) {
                kolor = GREEN;
            }
            else if (WylosowanyKolor(num) == "CZERWONY") {
                kolor = RED;
            }
            // Środkowe pole (offset == 0) podświetlamy przez odwrócenie kolorów tła i tekstu
            string podswietlenie = "";
            if (offset == 0) {
                podswietlenie = ZAMIENKOLORY;
            }
            // Wyrównujemy szerokość pola do 8 znaków (inne spacje dla liczb 1-cyfrowych i 2-cyfrowych)
            string napis = "";
            if (num == 37) {
                napis = "   00   ";
            }
            else if (num < 10) {
                napis = "   " + to_string(num) + "   ";
            }
            else {
                napis = "  " + to_string(num) + "   ";
            }
            cout << BOLD << kolor << podswietlenie << napis << RESET << "|";
        }
        cout << "\n        +--------+--------+--------+--------+--------+--------+--------+     \n";
        cout << YELLOW << BOLD << "                                      ^                                      \n";
        cout << "                                      |                                      \n" << RESET;
        // Komunikat pod paskiem zależny od tego, czy to ostatnia klatka animacji
        if (k == kroki) {
            string wynikTekst = (wylosowanaLiczba == 37) ? "00" : to_string(wylosowanaLiczba);
            cout << "\n" << BOLD << GREEN << "                     >>> KULKA ZATRZYMALA SIE NA: " << wynikTekst << " <<<" << RESET << "\n\n";
        }
        else {
            cout << "\n" << DIM << "                         Kulka tańczy, portfel drży...                     " << RESET << "\n\n";
        }

        // Symulacja zwalniania koła
        int pauzaMs = 35;
        if (k > 18) {
            pauzaMs = 65;
        }
        if (k > 26) {
            pauzaMs = 120;
        }
        if (k > 33) {
            pauzaMs = 220;
        }
        if (k > 36) {
            pauzaMs = 360;
        }

        this_thread::sleep_for(chrono::milliseconds(pauzaMs));
        aktualnyIndeks = (aktualnyIndeks + 1) % 38;
    }
    cout << POKAZ;
}
Pieniadze zagrajWRuletkeAmeryka(Pieniadze stawka, mt19937_64& generator)
{
    Pieniadze pulaRundy = stawka;
    MenuRuletkaAmeryka();
    cout << "Twój aktualny bilans to: $" << pulaRundy << endl;
    cout << "Ile zakładów chcesz postawic? (LIMIT: 5 zakładów na rundę)" << endl;
    int il_zakladow;
    cout << "Ilość zakładów: ";
    cin >> il_zakladow;
    cin.ignore(10000, '\n');
    while (cin.fail() or il_zakladow > 5 or il_zakladow < 0) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Błędna ilość zakładów. Wprowadź liczbę od 0 do 5: ";
        cin >> il_zakladow;
    }
    if (il_zakladow == 0) {
        throw PowrotDoMenu{};
    }
    vector<string> typy_zakladow = { "A1", "A2", "A3", "B1", "B2", "B3", "B4", "B5", "B6", "B7"};
    vector<string> typy_zakladow_spr;
    vector<pair<int, int>> wybory(il_zakladow);
    vector<pair<string, Pieniadze>> zaklady(il_zakladow);
    cout << "Wprowadź swoje zakłady w formacie: [typ zakładu (1-10)] [stawka]" << endl;
    for (int i = 0; i < il_zakladow; ++i) {
        cout << CLEAR;
        MenuRuletkaAmeryka();
        cout << "Zakład " << (i + 1) << ": ";
        string typ;
        Pieniadze kwota;
        cin >> typ >> kwota;
        bool duplikat = true;
        while (duplikat) {
            duplikat = false;
            if (typ == "2" and find(typy_zakladow_spr.begin(), typy_zakladow_spr.end(), "Kolor") != typy_zakladow_spr.end()) {
                duplikat = true;
            }
            if (typ == "3" and find(typy_zakladow_spr.begin(), typy_zakladow_spr.end(), "Parzystość") != typy_zakladow_spr.end()) {
                duplikat = true;
            }
            if (duplikat) {
                cout << "Juz obstawiles ten zaklad w tej rundzie! Podaj inny [typ] [stawka]: ";
                cin.clear();
                cin.ignore(10000, '\n');
                cin >> typ >> kwota;
            }
        }
        while (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Błędny format! Podaj ponownie [typ zakładu] [stawka]: ";
            cin >> typ >> kwota;
        }
        typ = RodzajZakladu(typ);
        while (cin.fail() or typ == "" or kwota > pulaRundy or kwota < MinStawka(typ)) {
            cin.clear();
            cin.ignore(10000, '\n');
            if (typ == "") {
                cout << "Nieznany typ zakładu! Wybierz numer od 1 do 9 oraz kwotę: ";
            }
            else if (kwota > pulaRundy) {
                cout << "Nie masz tyle w puli rundy (pozostało: $" << pulaRundy << "). Podaj ponownie [typ] [kwota]: ";
            }
            else if (kwota < MinStawka(typ)) {
                cout << "Minimalna kwota dla tego zakładu to $" << MinStawka(typ) << ". Podaj ponownie [typ] [kwota]: ";
            }
            else {
                cout << "Błędne dane! Podaj ponownie [typ (1-10)] [kwota]: ";
            }
            cin >> typ >> kwota;
            typ = RodzajZakladu(typ);
        }
        while (kwota < MinStawka(typ)) {
            cout << "Stawka jest zbyt niska. Minimalna stawka dla tego zakładu to: " << MinStawka(typ) << endl;
            cout << "Podaj ponownie stawkę: " << endl;
            cin >> kwota;
        }
        zaklady[i] = make_pair(typ, kwota);
        pulaRundy = odejmij(pulaRundy, kwota);
        cout << "Świetny wybór! W przypadku wygranej, poza tym co postawiłeś/aś, otrzymasz dodatkowo aż $" << Mnoznik(typ, kwota) << endl;
        cout << "Podaj proszę gdzie chcesz postawić zakład " << endl;
        cout << CLEAR;
        if (typ == "A1") {
            typy_zakladow_spr.push_back("Kolor");
            banerKolor();
            cout << "Dla koloru (Czerwony = 1, Czarny = 2): ";
            cin >> wybory[i].first;
            while (cin.fail() or (wybory[i].first != 1 and wybory[i].first != 2)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i].first;
            }
        }
        if (typ == "A2") {
            typy_zakladow_spr.push_back("Parzystość");
            banerParzyste();
            cout << "Dla parzystości (Parzyste = 1, Nieparzyste = 2): ";
            cin >> wybory[i].first;
            while (cin.fail() or (wybory[i].first != 1 and wybory[i].first != 2)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i].first;
            }
        }
        if (typ == "A3") {
            typy_zakladow_spr.push_back("Połowy");
            banerPolowy();
            cout << "Dla przedziału ([1-18] = 1, [19-36] = 2): ";
            cin >> wybory[i].first;
            while (cin.fail() or (wybory[i].first != 1 and wybory[i].first != 2)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i].first;
            }
        }
        if (typ == "B1") {
            typy_zakladow_spr.push_back("Konkretna Liczba");
            banerLiczbaAmeryka();
            cout << "Podaj konkretną liczbę (0 - 36, dla 00 wpisz 37): ";
            cin >> wybory[i].first;
            while (cin.fail() or wybory[i].first < 0 or wybory[i].first > 37) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz: ";
                cin >> wybory[i].first;
            }
        }
        if (typ == "B2") {
            typy_zakladow_spr.push_back("Tuzin/Kolumna");
            banerTuzinyKolumny();
            cout << "Podaj odpowiednio 1 - Tuzin (1), 2 - Tuzin (2), 3 - Tuzin (3), 4 - Kolumna (1), 5 - Kolumna (2), 6 - Kolumna (3): ";
            cin >> wybory[i].first;
            while (cin.fail() or wybory[i].first < 1 or wybory[i].first > 6) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i].first;
            }
        }
        if (typ == "B3") {
            typy_zakladow_spr.push_back("Corner");
            banerCorner();
            PlanszaAmeryka();
            cout << "Dla Cornerów podaj odpowiedni numer z przedziału (1-22): ";
            cin >> wybory[i].first;
            while (cin.fail() or wybory[i].first < 1 or wybory[i].first > 22) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać samą liczbę z przedziału 1-22: ";
                cin >> wybory[i].first;
            }
        }
        if (typ == "B4") {
            typy_zakladow_spr.push_back("Para");
            banerPary(true);
            PlanszaAmeryka();
            cout << "Dla Pary podaj dwie sąsiadujące liczby z planszy (oddzielone spacją): ";
            cin >> wybory[i].first >> wybory[i].second;
            while (cin.fail() or !CzyPoprawnaParaAmeryka(wybory[i].first, wybory[i].second)) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Te liczby nie tworza poprawnej pary na stole! Sprobuj ponownie (np. 1 2 lub 1 4): ";
                cin >> wybory[i].first >> wybory[i].second;
            }
        }
        if (typ == "B5") {
            typy_zakladow_spr.push_back("Street");
            banerStreet();
            PlanszaAmeryka();
            cout << "Dla Street podaj pierwsza liczbe z rzedu (1, 4, 7, 10, 13, 16, 19, 22, 25, 28, 31, 34): ";
            cin >> wybory[i].first;
            while (cin.fail() or wybory[i].first < 1 or wybory[i].first > 34 or wybory[i].first % 3 != 1) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybor. Podaj liczbe z poczatku rzedu (1-34): ";
                cin >> wybory[i].first;
            }
        }
        if (typ == "B6") {
            typy_zakladow_spr.push_back("SixLine");
            banerSixLine();
            PlanszaAmeryka();
            cout << "Dla Six Line podaj pierwsza liczbe z dwoch rzedow (1, 4, 7, 10, 13, 16, 19, 22, 25, 28, 31)" << endl;
            cin >> wybory[i].first;
            while (cin.fail() or wybory[i].first < 1 or wybory[i].first > 31 or wybory[i].first % 3 != 1) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybor. Podaj liczbe z poczatku Six Line: ";
                cin >> wybory[i].first;
            }
        }
        if (typ == "B7") {
            typy_zakladow_spr.push_back("TopLine");
            banerTopLine();
            PlanszaAmeryka();
            wybory[i].first = 0;
            cout << "Zakład Top Line obejmuje liczby: 0, 00, 1, 2, 3." << endl;
            this_thread::sleep_for(chrono::milliseconds(1500));
        }

    }
    cin.ignore(10000, '\n'); //Czyszczenie znaku nowej linii z bufora cin przed powrotem do main()
    cout << "Koniec zakładów, dziękuję! Oto podsumowanie Twoich zakładów:" << endl;
    for (int i = 0; i < il_zakladow; i++) {
        cout << typy_zakladow_spr[i] << " - " << zaklady[i].first << " - $" << zaklady[i].second << endl;
    }
    this_thread::sleep_for(chrono::milliseconds(2400));

    int liczba = losuj(generator, 0, 37);
    animacjaRuletkiAmeryka(liczba);
    Pieniadze wygrana = 0;
    for (int i = 0; i < il_zakladow; i++) {
        if (Wygrana(liczba, wybory[i], zaklady[i].first)) {
            Pieniadze wygrana_zaklad = zaklady[i].second + Mnoznik(zaklady[i].first, zaklady[i].second);
            cout << BOLD << GREEN << "Zakład " << (i + 1) << " wygrał! Otrzymujesz: $" << Mnoznik(zaklady[i].first, zaklady[i].second) << endl;
            cout << RESET;
            wygrana += wygrana_zaklad;
        }
        else {
            cout << "Zakład " << (i + 1) << " przegrał." << endl;
        }
    }
    cout << endl;
    cout << "Łączna wygrana: $" << wygrana << endl;
    if (wygrana == 0) {
        cout << "Niestety, tym razem nie udało się wygrać. Spróbuj ponownie!" << endl;
    }
    else {
        pulaRundy = dodaj(pulaRundy, wygrana);
        cout << "Gratulacje! Twój nowy bilans to: $" << pulaRundy << endl;
    }
    return pulaRundy;
}

int main()
{
    cout << CLEAR;
    banerRuletka();
    Pieniadze bilans = 0;
    PowitanieRuletka();
    while (1) {
        try {
            bilans = wczytajBilans();
            break;
        }
        catch (const exception& blad) {
            cout << RED << blad.what() << RESET << "\nPopraw " << PLIK << " i naciśnij Enter (q = wyjście): ";
        }

        string odpowiedz;
        if (!getline(cin, odpowiedz) or odpowiedz == "q" or odpowiedz == "Q") {
            return 1;
        }
    }
    random_device zrodloLosowosci;
    mt19937_64 generator(zrodloLosowosci());
    // Zewnętrzna pętla: Menu wyboru wersji ruletki
    while (true) {
        char wersja = wybierzWariantRuletki();
        if (wersja == 'W') {
            cout << BOLD << YELLOW << "Dziękujemy za grę! Do zobaczenia!\n" << RESET;
            break;
        }

        if (wersja == 'E') {
            cout << "W takim razie, witamy w wersji EUROPEJSKIEJ ruletki!" << endl;
        }
        else {
            cout << "W takim razie, witamy w wersji AMERYKAŃSKIEJ ruletki!" << endl;
        }
        // Wewnętrzna pętla: Rozgrywka w wybranym wariancie
        while (true) {
            if (bilans < MIN_STAWKA) {
                cout << "\n" << YELLOW << "Zostało Ci za mało na minimalną stawkę. Bilans zostaje zresetowany do " << BILANS_PO_RESECIE << ". Pozdrawiam." << RESET << "\n";
                bilans = BILANS_PO_RESECIE;
                try {
                    zapiszBilans(bilans);
                }
                catch (const exception& blad) {
                    cout << RED << "Nie udało się zapisać resetu: " << blad.what() << RESET << '\n';
                }
            }
            try {
                Pieniadze stawka = wczytajStawke(bilans);
                if (stawka == 0) {
                    cout << CLEAR;
                    break; // Wychodzi z pętli rozgrywki i wraca do wybierzWariantRuletki()
                }
                Pieniadze nowyBilans = odejmij(bilans, stawka);
                Pieniadze wyplata;
                if (wersja == 'E') {
                    wyplata = zagrajWRuletkeEuropa(stawka, generator);
                }
                else {
                    wyplata = zagrajWRuletkeAmeryka(stawka, generator);
                }
                nowyBilans = dodaj(nowyBilans, wyplata);

                zapiszBilans(nowyBilans);
                bilans = nowyBilans;

                cout << "Nowy bilans:" << BOLD << GREEN << bilans << RESET << '\n';
            }
            catch (const overflow_error&) {
                cout << YELLOW << "Bilans zostaje zresetowany do " << BILANS_PO_RESECIE << ". Pozdrawiam." << RESET << "\n";
                bilans = BILANS_PO_RESECIE;
                try {
                    zapiszBilans(bilans);
                }
                catch (const exception& blad) {
                    cout << RED << "Nie udało się zapisać resetu: " << blad.what() << RESET << '\n';
                }
            }
            catch (const exception& blad) {
                cout << "\n" << BOLD << RED << "Błąd: " << RESET << RED << blad.what() << RESET << '\n';
                cout << DIM << "Runda anulowana. Spróbuj jeszcze raz." << RESET << "\n";
            }
        }
    }
    return 0;
}