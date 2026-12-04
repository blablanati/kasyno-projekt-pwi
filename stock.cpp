#include <iostream>
#include <stdexcept>
#include <vector>
#include <fstream>
#include <atomic>
#include <mutex>
#include <thread>
#include <chrono>
#include <queue>

using namespace std;
using namespace std::chrono;

using money = unsigned long long;
using ull = unsigned long long;
using lui = long unsigned int;

const string IN_PATH = "stock_market.txt";

const money LIMIT = 1e17;
const money MIN_VAL = 1;
const money AFTER_RESET = 1000;

class InputHandler
{
	private:
		mutex mtx;
		queue<string> mssgs;
		atomic<bool> running{true};
		thread worker;


		void listen() {
			string line;
			while(running && getline(cin, line)) {
				lock_guard<mutex> lock(mtx);
				mssgs.push(line);
			}
		}
	public:
		InputHandler() : worker(&InputHandler::listen, this) {}

		~InputHandler() {
			running = false;
			if(worker.joinable()) worker.detach();
		}

		bool is_running() const {
			return running;
		}

		void stop() {
			running = false;
		}

		optional<string> poll() {
			lock_guard<mutex> lock(mtx);
			if(mssgs.empty()) return nullopt;

			string next = mssgs.front();
			mssgs.pop();
			return next;
		}

		void clear() {
			lock_guard<mutex> lock(mtx);
			queue<string> empty;
			swap(mssgs, empty);
		}
};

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

money readBalance(){
    ifstream plik(IN_PATH);
    string tekst;
    if(!plik or !getline(plik, tekst)){
        throw runtime_error("Nie można odczytać "+IN_PATH+".");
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
    ofstream plik(IN_PATH);
    if(!plik){
        throw runtime_error("Nie można zapisać "+IN_PATH+".");
    }
    plik<<balance<<'\n';
    plik.flush();
    if(!plik){
        throw runtime_error("Błąd zapisu bilansu.");
    }

    return;
}
/*
money wczytajStawke(money bilans, spolka sp){
    cout<<"\nTwój bilans: "<<bilans<<format("\nPadaj liczbę akcji spółki {}, które chcesz kupić\n(maksymalnie: {}, cena jednej akcji: {})\n", sp.name, sp.avaible_stock, sp.stock_val);
    string tekst;
    
    if(!getline(cin,tekst)){
        return 0;
    }
    
    money stawka=stom(tekst);

    if(stawka==0) return 0;
    if(stawka<MIN_STAWKA){
        throw runtime_error("Minimalna stawka to "+to_string(MIN_STAWKA)+".");
    }
    if(stawka>bilans) {
        throw runtime_error("Nie masz wystarczającej ilości pieniędzy.");
    }
    return stawka;
}
*/
struct spolka
{
	string name;
	money stock_val;
	ull avaible_stock;
	double variance;
	
	spolka(string nm = "N", money val = 0, ull start_stock = 1, double start_var = 0):
		name(nm), stock_val(val), avaible_stock(start_stock), variance(start_var) {}
};

vector<spolka> market(0);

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
		throw exception();
	
	int i = poi;
	while(s[i] != ' ' && i < (int)s.size())
	{
		extr += s[i];
		i++;
	}
	
	return extr;

}

void menu()
{
	cout<<"WITAJ NA STOCK MARKECIE, CO CHCESZ ZROBIĆ?\n";
	cout<< "1 - otwórz portfolio\n2 - otwórz listę spółek\n3 - otwórz wykres wartości akcji\n4 - 6 7\n";
	
}

void portf()
{
	

	return;
}

void stock_list()
{


	return;
}

void graph(InputHandler& input)
{
	

	return;
}

void commandHandler(InputHandler& input, bool& clearLine, int height)
{
	if(auto inp_cmd = input.poll())
	{
		clearLine = true;

		string cmd = *inp_cmd;
		input.clear();

		if(cmd == "q" || cmd == "quit")
		{
			input.stop();
			return;
		}
		//menu
		if(cmd == "0") menu();

		//portfolio
		if(cmd == "1") portf();
		
		//lista spółek
		if(cmd == "2") stock_list();
		
		//wykres spółki
		if(cmd == "3") graph(input);
	}

	return;
}

void updateMarket()
{
	
	
	return;
}

void setup()
{
	market.resize(0);
	ifstream fin;
	fin.open(IN_PATH);
	
	string s;

	while(getline(fin, s))
	{
		try
		{
			string name = extract(s, ' ', 1);
			money val = stom(extract(s, ' ', 2));
			ull av_stock = stom(extract(s, ' ', 3));
			double var = stod(extract(s, ' ', 4));

			spolka sp(name, val, av_stock, var);

			market.push_back(sp);
		}
		catch(const exception& exc)
		{
			cout<<"Plik "+IN_PATH+" jest uszkodzony, błędne dane w wierszu \""+s+"\"\n";
			throw runtime_error("INVALID MARKET DATA");
		}
	}

	for(lui i = 0; i < market.size(); i++)
		for(lui j = i; j < market.size()-1; j++)
			if(market[j].name > market[j+1].name)
				swap(market[j], market[j+1]);

	return;
}

void render()
{
	string screen = "";

	//synchronizuj wypisywanie
	screen += "\033[?2026h\033[H";
	ifstream title;
	title.open("stock_market_title.txt");

	while(!title.eof())
	{
		string s;
		getline(title, s);
		screen += s + "\033[K\033[1E";
	}
	title.close();

	screen += "\033[?2026l";

	
	cout<<screen<<flush;
}

void reRender(bool clearInput, int height)
{
	string screen = "";

	//synchronizuj wypisywanie i zapamiętaj pozycję kursora
	screen += "\033[?2026h\033[s\033[H";
	ifstream title;
	title.open("stock_market_title.txt");

	while(!title.eof())
	{
		screen += "\r";
		string s;
		getline(title, s);
		screen += s + "\033[K\033[1B";
	}
	title.close();

	screen += format("\033[{}B", height);
	
	if(clearInput) screen += "\033[0J";
	else screen += "\033[u";

	screen += "\033[?2026l";

	
	cout<<screen<<flush;
}

int main()
{
	//otwórz pusty ekran nad terminalem
	cout<<"\033[?1049h \033[H";
	
	//wczytaj dane z stock_market.txt
	setup();
	render();
	menu();
	InputHandler input;
	
	string last_cmd = "none";
	bool clearInputLine = false;
	int height = 5;

	auto next_tick = steady_clock::now();
	const auto tick_interval = milliseconds(500);

	while(input.is_running())
	{
		clearInputLine = false;
		
		//wczytaj input użytkownika
		commandHandler(input, clearInputLine, height);

		//update'owanie giełdy co 30 sekund	
		auto now = steady_clock::now();
		if(now >= next_tick)
		{
			//zmień giełdę
			updateMarket();	

			next_tick = now + tick_interval;
		}
		
		
		this_thread::sleep_for(milliseconds(16));
	}
	
	//zamknij otwarty ekran (wraca do terminala z którego uruchomiono program)
	cout<<"\033[?1049l";
	return 0;
}
