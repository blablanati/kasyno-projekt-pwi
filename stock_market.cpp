#include <thread>
#include <iostream>
#include <fstream>
#include <stdexcept>
#include <random>
#include <chrono>
#include <map>
#include <vector>
#include <string> //string i vector niby są w innych bibliotekach, ale na wszelki wypadek

using namespace std;

typedef unsigned long long money;
typedef	unsigned long long ull;
typedef unsigned int ui;

/* output parameters */

const string START = "\033[H";
const string CLEAR = "\033[2J\033[3J\033[H";
const string CLEARDOWN = "\033[0J";
const string HIDECRSR = "\033[?25l";
const string SHOWCRSR = "\033[?25h";
const string CLEARLINE = "\033[2K";
const string CLEARLEFT = "\033[1K";
const string CLEARRIGHT = "\033[0K";
const string UP = "\033[1A";

const string RESET = "\033[0m";
const string BOLD = "\033[1m";
const string RED = "\033[31m";
const string GREEN = "\033[32m";
const string YELLOW = "\033[33m";
const string WHITE = "\033[37m";
const string GOLDB = "\033[1;93m";
const string DIM = "\033[2m";
const int menuHight = 7;

const string SEPARATOR = "============================================================================================\n";
const string SPACER = "                              ";
/* file data */

const string COMP_LIST = "comp_list.txt";
const string PORTFOLIO = "portfolio.txt";
const string BAL = "bilans.txt";

const string params = "params.txt";

/* simulation data */

const int tickTime = 3600; //update every hour
const money LIMIT = 1000000000000ULL; //1e12
random_device source;
mt19937_64 generator(source());

int losuj(int minimum, int maksimum){
    uniform_int_distribution<int> rozklad(minimum, maksimum);
    return rozklad(generator);
}

/* data handling */

//wyciąga pos-ty fragment s przy podzieleniu znakami key (jeśli nie ma wystarczająco dużo fragmentów, zwraca pusty napis)
string extract(string s, char key, int pos)
{
	string extr = "";
	pos--;
	unsigned int poi = 0;
	while(pos > 0)
	{
		if(s[poi] == key) pos--;
		poi++;
		if(poi >= s.size()) break;
	}
	if(pos > 0)
	{
		return "";
	}
	
	int i = poi;
	while(s[i] != ' ' && i < (int)s.size())
	{
		extr += s[i];
		i++;
	}
	
	return extr;
}

money dodaj(money a, money b){
    if(a>LIMIT-b){
        throw overflow_error("Przekroczono limit pieniędzy.");
    }
    return a+b;
}

money odejmij(money a, money b){
    if(b>a){
        throw runtime_error("Nie masz wystarczających środków.");
    }
    return a-b;
}

//STOM = String TO Money, zmieniona nazwa funkcji tekstNaLiczbę()
money stom(const string& tekst){
    if(tekst.empty()){
        throw runtime_error("Nie wpisano liczby.");
    }
    for(char znak:tekst){
        if(znak<'0' or znak>'9'){
            throw runtime_error("Wpisz samą liczbę, bez kropek i spacji.");
        }
    }
    try{
        return stoull(tekst);
    }
    catch (const out_of_range&){
        throw runtime_error("Wpisana liczba jest zbyt duża.");
    }
    catch (const invalid_argument&){
        throw runtime_error("Podany tekst nie jest interpretowalny jako liczba.");
    }
}

/* input-output processing */

void sleep(int seconds)
{
	this_thread::sleep_for(chrono::milliseconds(seconds * 1000));
	return;
}

money readBalance(){
    ifstream plik(BAL);
    string tekst;
    if(!plik or !getline(plik, tekst)){
        throw runtime_error("Nie można odczytać "+BAL+".");
    }
    while(!tekst.empty() and (tekst.back()=='\r' or tekst.back()==' ' or tekst.back()=='\t')){
        tekst.pop_back();
    }
    while(!tekst.empty() and (tekst.front()==' ' or tekst.front()=='\t')){
        tekst.erase(0,1);
    }
    money bilans=stom(tekst);
    
    if(bilans>LIMIT){
        throw runtime_error("Bilans w pliku przekracza limit ("+to_string(LIMIT)+"). Popraw go.");
    }
    return bilans;
}

void writeBalance(money balance){
    ofstream plik(BAL);
    if(!plik){
        throw runtime_error("Nie można zapisać "+BAL+".");
    }
    plik<<balance<<'\n';
    plik.flush();
    if(!plik){
        throw runtime_error("Błąd zapisu bilansu.");
    }

    return;
}

ull getTimeStamp()
{
	ifstream fin;
	fin.open("params.txt");
	string line;
	getline(fin, line);
	try
	{
		return stoull(line);
	}
	catch(const exception& e)
	{
		return 0;
	}
}
void catchUp(ui ticks)
{
	//ta funkcja będzie symulować zmianę giełdy od czasu ostatniego wyłączenia do włączenia
}

//obecny czas w sekundach, potrzebny do catchUp
ull nowTime()
{
	using namespace chrono;
	return duration_cast<seconds>(system_clock::now().time_since_epoch()).count();
}

//liczy ile ticków (zmian giełdy) minęło od ostatniego wyłączenia programu
ui ticksOwed(ull lastSave)
{
	ull currentTime = nowTime();
	return (ui)((currentTime - lastSave)/tickTime);
}

struct company
{
	string name;
	string ticker;
	double sharePrice;
	double volatility; //tendencja do zmiany wartości akcji: dodatnia to tendencja wzrostowa, ujemna to spadkowa, wartość to jak bardzo może się zmienić
	
	company(string nm, string tckr, double price, double volat) :
		name(nm), ticker(tckr), sharePrice(price), volatility(volat) {}

};
vector<company> compList;

company getComp(string nm)
{
	for(ui i = 0; i < compList.size(); i++)
		if(compList[i].name == nm) return compList[i];
	//tu powinno być jakieś handlowanie jeśli nie ma firmy o tickerze tckr ale tak się nie stanie
	//więc zwracam cokolwiek żeby nie było warningów
	return compList[0];
}

//portfel gracza
class Portfolio
{
	private:
		map<string, ull> _holdings; //akcje jakich firm ma oraz ile ich ma
		map<string, ull> _active_orders; //aktywne polecenia
	public:
		money cash;
		int loadHoldings();
		void createOrder();
		void deleteOrder();
		void printHoldings();
		void printOrders();
};

int Portfolio::loadHoldings()
{
	ifstream fin;
	fin.open(PORTFOLIO);
	if(!fin) return 0;

	string line;
	int i = 1;
	while(getline(fin, line))
	{
		string nm, quant_str;
		
		nm = extract(line, ' ', 1);
		quant_str = extract(line, ' ', 2);

		if(nm == "" || quant_str == "")
		{
			return -i;
		}
		
		ull quant;
		try
		{
			quant = stoull(quant_str);
		}
		catch (exception& e)
		{
			return -i;
		}
		_holdings[nm] = quant;
		i++;
	}

	return 1;
}

void Portfolio::printHoldings()
{
	//pętla po wszystkich niepustych holdingach gracza
	for(const auto& [nm, quant] : _holdings)
	{
		company c = getComp(nm);
		cout<<GREEN<<c.name<<RESET;
		cout<<" ("+c.ticker+"): "<<quant<<" sztuk po "<<GOLDB+"$"<<c.sharePrice<<"\n"<<RESET;
	}
}

class Market
{
	private: 
		mt19937_64 _rng{random_device{}()}; // generator do losowej zmiany giełdy
		ull tickCount = 0;
	
	public: 
		//odtworzenie giełdy z pliku tekstowego, zwraca inty do error handlingu
		int loadMarket();
		//zasymuluj jedną zmianę rynku
		void tick();
		//gracz kupuje akcje
		bool buy(Portfolio& p, string tckr, int count);
		//gracz sprzedaje akcje
		bool sell(Portfolio& p, string tckr, int count);
};

int Market::loadMarket()
{
	ifstream fin;
	fin.open(COMP_LIST);
	if(!fin) return 0;

	string line;
	int i = 1;
	while(getline(fin, line))
	{
		string nm, tckr;
		string volat_str, price_str;
		
		nm = extract(line, ' ', 1);
		tckr = extract(line, ' ', 2);
		price_str = extract(line, ' ', 3);
		volat_str = extract(line, ' ', 4);

		if(nm == "" || tckr == "" || volat_str == "" || price_str == "")
		{
			return -i;
		}
		
		double volat, price;
		try
		{
			volat = stod(volat_str);
			price = stod(price_str);
		}
		catch (exception& e)
		{
			return -i;
		}

		company comp(nm, tckr, volat, price);

		//dodaje do GLOBALNEJ listy firm na giełdzie
		compList.push_back(comp);
		i++;
	}

	return 1;
}

//stan gry: portfel gracza i giełda, timeStamp zapisuje kiedy był ostatni moment zmiany rynku, w formacie POSIXowym (przy zmianie rynku zapisuje nowTime() jako timeStamp)
struct State
{
	Market market;
	Portfolio player;
	ull timeStamp;
};

void title()
{
	cout<<CLEAR+GOLDB+""
	" _____  _____   ___    ____   _   __    __     __      __      _____    _   __ _____  _____\n"
	"/  ___||_   _| / _ \\  / ___| | | / /   |  \\   /  |    /  \\    |  _  \\  | | / /|  ___||_   _|\n"
	"| |___   | |  | | | || |     | |/ /    | | \\_/ | |   / __ \\   | |_| |  | |/ / | |__    | |\n"
	"\\___  \\  | |  | | | || |     |   |     | |\\   /| |  / /__\\ \\  |     /  |   |  |  __|   | |\n"
	" ___| |  | |  | |_| || |___  | |\\ \\    | | \\_/ | | /  ____  \\ | |\\  \\  | |\\ \\ | |___   | |\n"
	"\\_____/  |_|   \\___/  \\____/ |_| \\_\\   |_|     |_|/__/    \\__\\|_| \\__\\ |_| \\_\\|_____|  |_|\n"
	"\n\n"+RESET;
}

void menu()
{
	title();
	cout<<"Witaj na giełdzie, co chcesz zrobić?\n";
	cout<<"\n"
		"1 - wyświetl portfolio\n"
		"2 - wyświetl obecny stan giełdy\n"
		"3 - wyświetl historię wartości akcji danej firmy (WIP)\n"
		"4 - złóż nowe polecenie zakupu/sprzedaży akcji\n"
		"5 - anuluj aktywne polecenie zakupu/sprzedaży\n"
		"6 - wyświetl informacje o giełdzie\n"
		"Q - wyjdź (również \"q\")\n";
}

void clearMenu()
{
	string up = "\033[" + to_string(menuHight+1) + "A";
	cout<<up+CLEARDOWN<<flush;
	return;
}

int main()
{
	//potrzebne zmienne
	ifstream fin;
	money bal = 0;
	State stan;
	
	//wczytaj listę firm
	while(true)
	{
		int load = stan.market.loadMarket();
		switch(load)
		{
			case 0:
				cout<<"WYSTĄPIŁ NIEPRZEWIDZIANY BŁĄD Z PLIKIEM "+COMP_LIST+", NAPRAW GO!\n";
				break;
			case 1:
				break;
			default:
				cout<<"W PLIKU "+COMP_LIST+" JEST BŁĄÐ W LINII "<<load<<", NAPRAW GO!\n";
				break;
		}
		
		if(load == 1) break;

		cout<<"Jeśli chcesz zamknąć program, wpisz q lub Q. Jeśli naprawił*ś plik, to naciśnij enter\n";
		string ans;
		if(!getline(cin, ans) || ans == "Q" || ans == "q") return 1;
	}
	
	//wczytaj balans
	while(true)
	{
		try
		{
			bal = readBalance();
			break;
		}
		catch(const exception& e)
		{
			cout<<RED<<e.what()<<"\n"<<RESET;
		}
		cout<<"Jeśli chcesz zamknąć program, wpisz q lub Q. Jeśli naprawił*ś plik, to naciśnij enter\n";
		string ans;
		if(!getline(cin, ans) || ans == "Q" || ans == "q") return 1;
	}
	stan.player.cash = bal;
	//wczytaj akcje gracza
	while(true)
	{
		int load = stan.player.loadHoldings();
		sleep(1);
		switch(load)
		{
			case 0:
				cout<<"WYSTĄPIŁ NIEPRZEWIDZIANY BŁĄD Z PLIKIEM "+PORTFOLIO+", NAPRAW GO!\n";
				break;
			case 1:
				break;
			default:
				cout<<"W PLIKU "+PORTFOLIO+" JEST BŁĄD W LINII "<<load<<", NAPRAW GO!\n";
				break;
		}
		
		if(load == 1) break;

		cout<<"Jeśli chcesz zamknąć program, wpisz q lub Q. Jeśli naprawił*ś plik, to naciśnij enter\n";
		string ans;
		if(!getline(cin, ans) || ans == "Q" || ans == "q") return 1;
	}

	//nadrabianie czasu od ostatniego zamknięcia programu
	
	ull stamp = getTimeStamp();
	while(true)
	{
		if(stamp == 0)
		{
			cout<<RED<<BOLD<<"BŁĄD! "<<RESET<<"PLIK "+params+" JEST USZKODZONY, NAPRAW GO!\n";
			cout<<"Jeśli chcesz zamknąć program, wpisz q lub Q. Jeśli naprawił*ś plik, to naciśnij enter\n";
			cout<<"Jeśli nie jesteś w stanie naprawić pliku, wpisz r lub R. Spowoduje to pominięcie nadrabiania"
				" czasu od ostatniego zamknięcia (giełda będzie w dokładnie takim stanie, w jakim była).\n";
			string ans;
			getline(cin, ans);
			if(ans == "")
			{
				stamp = getTimeStamp();
				if(stamp == 0)
				{
					cout<<CLEAR<<"PLIK JEST DALEJ USZKODZONY!\n";
					continue;
				}
				break;
			}
			if(ans == "q" || ans == "Q") return 1;
			else if(ans == "r" || ans == "R")
			{
				//ostatni update ustawiamy na teraz
				stamp = nowTime();
				ofstream fout;
				fout.open(params);
				fout<<stamp;
				fout.close();
			}
			else
			{
				//użytkownik podał zły input, pomijamy ten input i czekamy na poprawny
				cout<<"NIEPRAWIDŁOWY INPUT!\n";
				sleep(2);
				cout<<CLEAR;
				continue;
			}
		}
		//zakładamy że timestamp jest prawidłowy
		break;
	}
	catchUp(ticksOwed(stamp));

	//symulacja i interakcja
	while(true)
	{
		menu();

		//interakcja
		string ans = "";
		getline(cin, ans);
		if(ans == "q" || ans == "Q") return 1;
		if(ans == "1")
		{
			clearMenu();
			
			cout<<GREEN<<BOLD<<SEPARATOR;
			cout<<SPACER+"         PORTFOLIO\n";
			cout<<SEPARATOR<<RESET<<"\n";

			cout<<"Twój aktualny bilans: "<<GOLDB+"$"<<bal<<RESET<<"\n\n";
			cout<<"Posiadane akcje:\n";
			stan.player.printHoldings();
			
			cout<<"\nAby wrócić do menu, wciśnij enter\n";
			getline(cin, ans);
			//wypisz balans i posiadane akcje
		}
		else if(ans == "2")
		{
			//lista firm
			clearMenu();
			//wyświetl listę firm i wartości akcji
		}
		else if(ans == "3")
		{
			//historia konkretnej firmy (bardzo WIP)
			clearMenu();
			//zapytaj którą firmę wyświetlić
			//wyświetl wartości akscji w ostatnim X czasu
		}
		else if(ans == "4")
		{
			//zakup/sprzedaż
			clearMenu();
			//wyświetl okno składania polecenia zakupu/sprzedaży
			//chyba nie będzie shortów, bo za łatwo exploitować to, że balans się resetuje do 1000
			//
			//jaka firma
			//kupuj czy sprzedaj
			//at market czy order
			//jeśli at market, to ile akcji i koniec
			//
			//jeśli order, to ile akcji
			//jakie entry
			//jaki stop loss
			//jaki target
			//zapisz order w portfolio
			//
			//zabierz pieniądze z konta, jeśli kupno, żeby zagwarantować, że order przejdzie
		}
		else if(ans == "5")
		{
			//anulowanie orderu
			clearMenu();
			//wyświetl listę aktywnych orderów
			//wczytaj które usunąć
			//usuń je
			//zwróć pieniądze
		}
		else if(ans == "6")
		{
			//informacje o giełdzie
			clearMenu();

			cout<<GREEN+BOLD<<SEPARATOR+SPACER<<"   Informacje o giełdzie\n"<<SEPARATOR<<RESET;
			cout<<"\n"+DIM+GREEN+""
				"Giełda obsługuje kupno/sprzedaż akcji \"at market\" oraz zlecenia w pozycji długiej,\n"
				"ale nie obsługuje pozycji krótkiej, ponieważ możnaby było wykorzystywać mechanikę\n"
				"resetowania balansu w przypadku utraty pieniędzy, żeby nie ponosić strat.\n";
			cout<<YELLOW+""
				"Aby złożyć zlecenie zakupu akcji danej firmy, wymagane jest posiadanie wystarczającego\n"
				"pokrycia finansowego (nie można wejść w debet) oraz po złożeniu zlecenia kupna z konta\n"
				"od razu zabierane są pieniądze potrzebne do sfinalizowania transakcji.\n";
			cout<<WHITE+""
				"Balans resetuje się wyłącznie w przypadku, gdy gracz nie ma żadnych pieniędzy oraz\n"
				"nie ma żadych akcji, które mógłby sprzedać.\n"<<RESET;
			cout<<"\nNaciśnij enter, aby powrócić do menu.\n";
			getline(cin, ans);
		}
		else
		{
			cout<<RED+BOLD+"BŁĄD! "<<RESET<<"Podano nieprawidłową opcję!\n";
			sleep(1);
		}
	}
}
