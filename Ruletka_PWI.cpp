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
#include <windows.h>
using namespace std;
using Pieniadze = unsigned long long;
const Pieniadze LIMIT = 1000000000000ULL;
const Pieniadze MIN_STAWKA = 10;
const Pieniadze BILANS_PO_RESECIE = 1000;
const string PLIK = "bilans.txt";

const string RESET = "\033[0m";
const string CLEAR = "\033[H\033[2J";
const string BOLD = "\033[1m";
const string DIM = "\033[2m";
const string RED = "\033[31m";
const string GREEN = "\033[32m";
const string YELLOW = "\033[33m";
const string MAGENTA = "\033[35m";
const string CYAN = "\033[36m";

//Doadać wersję amerykańską i animacje ruletki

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
            throw runtime_error("Wpisz sama liczbe, bez kropek i spacji.");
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
        throw runtime_error("Nie mozna odczytac " + PLIK + ".");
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
        throw runtime_error("Nie mozna zapisac " + PLIK + ".");
    }
    plik << bilans << '\n';
    plik.flush();
    if (!plik) {
        throw runtime_error("Blad zapisu bilansu.");
    }
}
Pieniadze wczytajStawke(Pieniadze bilans) {
    while (true) {
        cout << "\nTwoj bilans: " << bilans << "\nPodaj stawke, którą chcesz grać w ruletkę (minimum " << MIN_STAWKA << ", 0 = wyjscie): ";
        string tekst;
        if (!getline(cin, tekst)) {
            return 0; // Koniec strumienia (EOF)
        }
        try {
            Pieniadze stawka = tekstNaLiczbe(tekst);

            if (stawka == 0) return 0;
            if (stawka < MIN_STAWKA) {
                cout << "Blad: Minimalna stawka to " << MIN_STAWKA << ".\n";
                continue;
            }
            if (stawka > bilans) {
                cout << "Blad: Nie masz tyle pieniedzy.\n";
                continue;
            }
            return stawka;
        }
        catch (const exception&) {
            cout << "Blad: Podaj poprawna liczbe.\n";
        }
    }
}
int losuj(mt19937_64& generator, int minimum, int maksimum) {
    uniform_int_distribution<int> rozklad(minimum, maksimum);
    return rozklad(generator);
}

void plansza()
{
    cout << "    /-------------------------------------------------------------------------------------+" << endl;
    cout << "   /  |   3  |   6  |   9  |  12  |  15  |  18  |  21  |  24  |  27  |  30  |  33  |  36  |  Kolumna (1)" << endl;
    cout << "  |   |-----c2-----c4-----c6-----c8----c10----c12----c14----c16----c18----c20----c22------|" << endl;
    cout << "  | 0 |   2  |   5  |   8  |  11  |  14  |  17  |  20  |  23  |  26  |  29  |  32  |  35  |  Kolumna (2)" << endl;
    cout << "  |   |-----c1-----c3-----c5-----c7-----c9----c11----c13----c15----c17----c19----c21------|" << endl;
    cout << "   \\  |   1  |   4  |   7  |  10  |  13  |  16  |  19  |  22  |  25  |  28  |  31  |  34  |  Kolumna (3)" << endl;
    cout << "    \\------------------------------------------------------------------------------------+" << endl;
    cout << "      |      Tuzin (1): 1-12      |      Tuzin (2): 13-24     |      Tuzin (3): 25-36     |" << endl;
    cout << "      |   1 to 18   |    EVEN     |      RED    |    BLACK    |      ODD    |   19 to 36  |" << endl;
    cout << "      +-----------------------------------------------------------------------------------+" << endl;
    cout << "      * CORNER (4 liczby): podaj numer przeciecia c1 - c22 widoczny na krzyzowkach powyzej" << endl;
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
Pieniadze Mnoznik(string zaklad, Pieniadze stawka) {
	if (zaklad == "A1" or zaklad == "A2" or zaklad == "A3") { //kolor; parzystosc(nieparzystosc); niskie(lub wysokie)
		return 1*stawka;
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
    return 0;
}
Pieniadze MinStawka(string typ) {
    if (typ == "A1" or typ == "A2" or typ == "A3") {
        return 15;
    }
    return 10;
}
void MenuRuletka()
{
    plansza();
    cout << "   +-------------------------------------------+" << endl;
    cout << "   |  1) Konkretna liczba (0 - 36)      [35:1] |" << endl;
    cout << "   |  2) Kolor (Czerwone / Czarne)      [1:1]  |" << endl;
    cout << "   |  3) Parzyste / Nieparzyste         [1:1]  |" << endl;
    cout << "   |  4) Polowy (1-18 / 19-36)          [1:1]  |" << endl;
    cout << "   |  5) Tuziny (1-12 / 13-24 / 25-36)  [2:1]  |" << endl;
    cout << "   |     lub Kolumny (1, 2 lub 3)       [2:1]  |" << endl;
    cout << "   |  6) Cztery liczby (Corner)         [8:1]  |" << endl;
    cout << "   |  7) Dwie liczby (Pary)             [5:1]  |" << endl;
    cout << "   |  8) Trzy liczby (Street)           [11:1] |" << endl;
    cout << "   |  9) Sześć liczb (Six line)         [5:1]  |" << endl;
    cout << "   +-------------------------------------------+" << endl;
    cout << "Aby zakończyć grę, przy wpisywaniu ilości zakładów wpisz 0." << endl;
    cout << endl;
}
void PowitanieRuletka()
{
    cout << "\n======= Ruletka =======\n";
    cout << "Witaj w grze Ruletka! Jestem Krysia i będę dzisiaj Twoim krupierem! Wpisz proszę swój pseudonim i zaczynajmy!" << endl;
    string pseudonim;
    cin >> pseudonim;
}
string rodzaj_zakladu(string typ) {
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
    return "";
}
int kolumna(int liczba) {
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
int tuzin(int liczba) {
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
    for (int i = 0; i < cornery.size(); i++) {
		if (find(cornery[i].begin(), cornery[i].end(), liczba) != cornery[i].end()) {
			trafione.push_back("c" + to_string(i + 1));
		}
    }
    return trafione;
}
bool para(int wylosowana, int a, int b) {
    if (wylosowana == 0) {
        if (a > b){
            swap(a, b);
        }
        return (a == 0 && (b == 1 || b == 2 || b == 3));
    }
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
    return (wylosowana == a || wylosowana == b);
}
int street(int liczba) {
    if (liczba < 1 || liczba > 36) {
        return 0;
    }
    return (liczba - 1) / 3 + 1; // Zwraca numer rzędu od 1 (dla 1-3) do 12 (dla 34-36)
}
bool sixLine(int pierwsza, int wylosowana) {
    if (wylosowana < 1 || wylosowana > 36) {
        return false;
    }

    if (pierwsza < 1 || pierwsza > 31 || pierwsza % 3 != 1) {
        return false;
    }
    return (wylosowana >= pierwsza && wylosowana <= pierwsza + 5);
}
bool WygranaDla(int WylosowanaLiczba, int PodanaLiczba, string typ) {
    if (typ == "A1") {
        string wybranyKolor;
        if (PodanaLiczba == 1) {
            wybranyKolor = "CZERWONY";
        }
        else {
            wybranyKolor = "CZARNY";
        }

        if (WylosowanyKolor(WylosowanaLiczba) == wybranyKolor and WylosowanaLiczba != 0) {
            return true;
        }
        else {
            return false;
        }
    }
    if (typ == "A2") {
        if (WylosowanaLiczba % 2 != PodanaLiczba % 2 and WylosowanaLiczba != 0) {
            return true;
        }
        else {
            return false;
        }
    }
    if (typ == "A3") {
        if (((WylosowanaLiczba <= 18 and PodanaLiczba == 1) or (WylosowanaLiczba >= 19 and PodanaLiczba == 2)) && WylosowanaLiczba != 0) {
            return true;
        }
        else {
            return false;
        }
    }
    if (typ == "A4")
    {
		if (street(PodanaLiczba) == street(WylosowanaLiczba) && WylosowanaLiczba != 0) {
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
            if (tuzin(WylosowanaLiczba) == PodanaLiczba) {
                return true;
            }
            else {
                return false;
            }
        }
        else if (PodanaLiczba >= 4 and PodanaLiczba <= 6) {
            if (kolumna(WylosowanaLiczba) == PodanaLiczba - 3) {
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
        if (find(Corner(WylosowanaLiczba).begin(), Corner(WylosowanaLiczba).end(), trafione) != Corner(WylosowanaLiczba).end()) {
            return true;
        }
        else {
            return false;
        }
    }
	if (typ == "B4") {
        return (para(WylosowanaLiczba, PodanaLiczba, PodanaLiczba + 1) || para(WylosowanaLiczba, PodanaLiczba, PodanaLiczba + 3));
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
    return false;
}
Pieniadze zagrajWRuletke(Pieniadze stawka, mt19937_64& generator)
{
    static bool pierwszeWejscie = true; //zachowuje wartość między wywołaniami funkcji
    if (pierwszeWejscie) {
        PowitanieRuletka();
        pierwszeWejscie = false;
    }
    Pieniadze pulaRundy = stawka;
    MenuRuletka();
    cout << "Twój aktualny bilans to: $" << pulaRundy << endl;
    cout << "Ile zakładów chcesz postawic? (LIMIT: 5 zakładów na rundę)" << endl;
    int il_zakladow;
    cout << "Ilość zakładów: ";
    cin >> il_zakladow;
    while (cin.fail() or il_zakladow > 5 or il_zakladow < 0) {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "Błędna ilość zakładów. Wprowadź liczbę od 0 do 5: ";
        cin >> il_zakladow;
    }
    if (il_zakladow == 0) {
        cin.ignore(10000, '\n');
        return stawka;
    }
    vector<string> typy_zakladow = { "A1", "A2", "A3", "B1", "B2", "B3" };
    vector<pair<string, Pieniadze>> zaklady(il_zakladow);
    vector<int> wybory(il_zakladow);
    int postawioneZaklady = 0;
    cout << "Wprowadź swoje zakłady w formacie: [typ zakładu (1-6)] [stawka]" << endl;
    for (int i = 0; i < il_zakladow; ++i) {
        cout << "Zakład " << (i + 1) << ": ";
        string typ;
        Pieniadze kwota;
        cin >> typ >> kwota;
        while (cin.fail()) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Błędny format! Podaj ponownie [typ zakładu] [stawka]: ";
            cin >> typ >> kwota;
        }
        typ = rodzaj_zakladu(typ);
        while (cin.fail() or typ == "" or kwota > pulaRundy or kwota < MinStawka(typ)) {
            cin.clear();
            cin.ignore(10000, '\n');
            if (typ == "") {
                cout << "Nieznany typ zakładu! Wybierz numer od 1 do 6 oraz kwotę: ";
            }
            else if (kwota > pulaRundy) {
                cout << "Nie masz tyle w puli rundy (pozostało: $" << pulaRundy << "). Podaj ponownie [typ] [kwota]: ";
            }
            else if (kwota < MinStawka(typ)) {
                cout << "Minimalna kwota dla tego zakładu to $" << MinStawka(typ) << ". Podaj ponownie [typ] [kwota]: ";
            }
            else {
                cout << "Błędne dane! Podaj ponownie [typ (1-6)] [kwota]: ";
            }
            cin >> typ >> kwota;
            typ = rodzaj_zakladu(typ);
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

        if (typ == "A1") {
            cout << "Dla koloru (Czerwony = 1, Czarny = 2): ";
            cin >> wybory[i];
            while (cin.fail() or (wybory[i] != 1 and wybory[i] != 2)) {
                cin.clear();             
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i];
            }
        }
        if (typ == "A2") {
            cout << "Dla parzystości (Parzyste = 1, Nieparzyste = 2): ";
            cin >> wybory[i];
            while (cin.fail() or (wybory[i] != 1 and wybory[i] != 2)) {
                cin.clear();            
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i];
            }
        }
        if (typ == "A3") {
            cout << "Dla przedziału ([1-18] = 1, [19-36] = 2): ";
            cin >> wybory[i];
            while (cin.fail() or (wybory[i] != 1 and wybory[i] != 2)) {
                cin.clear();           
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i];
            }
        }
        if (typ == "B1") {
            cout << "Podaj konkretną liczbę: ";
            cin >> wybory[i];
            while (cin.fail() or wybory[i] < 0 or wybory[i] > 36 ) {
                cin.clear();              
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i];
            }
        }
        if (typ == "B2") {
            cout << "Podaj odpowiednio 1 - Tuzin (1), 2 - Tuzin (2), 3 - Tuzin (3), 4 - Kolumna (1), 5 - Kolumna (2), 6 - Kolumna (3): ";
            cin >> wybory[i];
            while (cin.fail() or wybory[i] < 1 or wybory[i] > 6) {
                cin.clear();            
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać jeszcze raz." << endl;
                cin >> wybory[i];
            }
        }
        if (typ == "B3") {
            cout << "Dla Cornerów podaj odpowiedni numer z przedziału (1-22): ";
            cin >> wybory[i];
            while (cin.fail() or wybory[i] < 1 or wybory[i] > 22) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybór. Proszę wpisać samą liczbę z przedziału 1-22: ";
                cin >> wybory[i];
            }
        }
        if (typ == "B4") {
			cout << "Dla Pary podaj pierwszą liczbę z pary (0-35): ";
			cin >> wybory[i];
			while (cin.fail() or wybory[i] < 0 or wybory[i] > 35) {
				cin.clear();
				cin.ignore(10000, '\n');
				cout << "Niepoprawny wybór. Proszę wpisać samą liczbę z przedziału 0-35: ";
				cin >> wybory[i];
			}
        }
        if (typ == "B5") {
            cout << "Dla Street podaj pierwsza liczbe z rzedu (1, 4, 7, ..., 34): ";
            cin >> wybory[i];
            while (cin.fail() or wybory[i] < 1 or wybory[i] > 34 or wybory[i] % 3 != 1) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybor. Podaj liczbe z poczatku rzedu (1-34): ";
                cin >> wybory[i];
            }
        }
        if (typ == "B6") {
            cout << "Dla Six Line podaj pierwsza liczbe z dwoch rzedow (1, 4, 7, 10, 13, 16, 19, 22, 25, 28, 31)"<< endl;
            cin >> wybory[i];
            while (cin.fail() or wybory[i] < 1 or wybory[i] > 31 or wybory[i] % 3 != 1) {
                cin.clear();
                cin.ignore(10000, '\n');
                cout << "Niepoprawny wybor. Podaj liczbe z poczatku Six Line: ";
                cin >> wybory[i];
            }
        }
        
    }
    cin.ignore(10000, '\n'); //Czyszczenie znaku nowej linii z bufora cin przed powrotem do main()
    cout << "Koniec zakładów, dziękuję!" << endl;
    cout << "Czas na losowanie! Kulka tańczy, portfel drży!" << endl; 

    this_thread::sleep_for(chrono::milliseconds(1000));

    cout << endl;
    int liczba = losuj(generator, 0, 36);
    cout << "Wylosowana liczba to: " << liczba << " o kolorze: " << WylosowanyKolor(liczba) << endl;
    cout << endl;
    Pieniadze wygrana = 0;
    for (int i = 0; i < il_zakladow; ++i) {
        if (WygranaDla(liczba, wybory[i], zaklady[i].first)) {
            Pieniadze wygrana_zaklad = zaklady[i].second + Mnoznik(zaklady[i].first, zaklady[i].second);
            cout << "Zakład " << (i + 1) << " wygrał! Otrzymujesz: $" << Mnoznik(zaklady[i].first, zaklady[i].second) << endl;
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
        cout << "Gratulacje! Twój nowy bilans to: $" << dodaj(pulaRundy, wygrana) << endl;
    }
    cout << "Dziękujemy za grę! Twój bilans wynosi: " << pulaRundy << endl;
    return pulaRundy;
}
int main()
{
    SetConsoleCP(1250);
    SetConsoleOutputCP(1250);
    Pieniadze bilans=0;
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
            if (stawka == 0) break;
            Pieniadze nowyBilans = odejmij(bilans, stawka);
            Pieniadze wyplata = zagrajWRuletke(stawka, generator);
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
	return 0;
}