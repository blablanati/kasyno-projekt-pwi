#include <iostream>
#include <fstream>
#include <string>
#include <random>
#include <stdexcept>
#include <thread>

using namespace std;

using Pieniadze=unsigned long long;
const Pieniadze LIMIT=1000000000000ULL;
const Pieniadze MIN_STAWKA=10;
const Pieniadze BILANS_PO_RESECIE=1000;
const string PLIK="bilans.txt";

// Klawisze ucieczki (ANSI)
const string RESET="\033[0m";
const string CLEAR="\033[H\033[2J";
const string BOLD="\033[1m";
const string DIM="\033[2m";
const string RED="\033[31m";
const string GREEN="\033[32m";
const string YELLOW="\033[33m";
const string MAGENTA="\033[35m";
const string CYAN="\033[36m";

Pieniadze dodaj(Pieniadze a, Pieniadze b){
	if(a>LIMIT-b){
		throw overflow_error("Przekroczono limit pieniędzy.");
	}
	return a+b;
}

Pieniadze odejmij(Pieniadze a, Pieniadze b){
	if(b>a){
		throw runtime_error("Nie masz wystarczających środków.");
	}
	return a-b;
}
Pieniadze tekstNaLiczbe(const string& tekst){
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

Pieniadze wczytajBilans(){
	ifstream plik(PLIK);
	string tekst;
	if(!plik or !getline(plik, tekst)){
		throw runtime_error("Nie można odczytać "+PLIK+".");
	}
	while(!tekst.empty() and (tekst.back()=='\r' or tekst.back()==' ' or tekst.back()=='\t')){
		tekst.pop_back();
	}
	while(!tekst.empty() and (tekst.front()==' ' or tekst.front()=='\t')){
		tekst.erase(0,1);
	}
	Pieniadze bilans=tekstNaLiczbe(tekst);
	if(bilans>LIMIT){
		throw runtime_error("Bilans w pliku przekracza limit ("+to_string(LIMIT)+"). Popraw go.");
	}
	return bilans;
}

void zapiszBilans(Pieniadze bilans){
	ofstream plik(PLIK);
	if(!plik){
		throw runtime_error("Nie można zapisać "+PLIK+".");
	}
	plik<<bilans<<'\n';
	plik.flush();
	if(!plik){
		throw runtime_error("Błąd zapisu bilansu.");
	}
}
Pieniadze wczytajStawke(Pieniadze bilans){
	cout<<"\n"<<BOLD<<"Twój bilans: "<<GREEN<<bilans<<RESET<<"\nPodaj stawkę (minimum "<<YELLOW<<MIN_STAWKA<<RESET<< ", 0 = wyjście): ";
	string tekst;
	if(!getline(cin,tekst)){
		return 0;
	}
	Pieniadze stawka=tekstNaLiczbe(tekst);

	if(stawka==0) return 0;
	if(stawka<MIN_STAWKA){
		throw runtime_error("Minimalna stawka to "+to_string(MIN_STAWKA)+".");
	}
	if(stawka>bilans) {
		throw runtime_error("Nie masz wystarczającej ilości pieniędzy.");
	}
	return stawka;
}

int losuj(mt19937_64& generator, int minimum, int maksimum){
	uniform_int_distribution<int> rozklad(minimum, maksimum);
	return rozklad(generator);
}

int wczytajLiczbe(int minimum, int maksimum){
	cout<<"Wybierz liczbę kulek od "<<CYAN<<minimum<<RESET<<" do "<<CYAN<<maksimum<<RESET<<": ";
	string tekst;
	if (!getline(cin, tekst)) {
		throw runtime_error("Nie udało się odczytać wyboru.");
	}

	Pieniadze liczba=tekstNaLiczbe(tekst);
	if(liczba<static_cast<Pieniadze>(minimum) or liczba>static_cast<Pieniadze>(maksimum)){
		throw runtime_error("Wybór jest poza zakresem.");
	}
	return static_cast<int>(liczba);
}

Pieniadze zagraj(Pieniadze stawka, mt19937_64& generator) {
	cout<<CLEAR<<BOLD<<MAGENTA<<"=== Tablica do plinko ==="<<RESET<<"\n";
	int const rozmiar = 8*2;
	char Tablica_gry[rozmiar+1][rozmiar+1];
	
	// b -> ball/piłeczka
	// n -> null/puste
	// p -> poprzeczka

	// generowanie tablicy
	Tablica_gry[0][0] = 'b';
	for (int i=0; i<rozmiar; i++){
		for (int j=0; j<=i+1; j++){
			if (i%2!=0 && j%2!=0){
				Tablica_gry[i][j] = 'p';
			} else {
				if (Tablica_gry[i][j]!= 'b'){
					Tablica_gry[i][j] = 'n';
				}
			}				
		}
	}

	bool gierka_trwa = true;
	int pozycja = 0;

	while (gierka_trwa)
	{
		// wyświetlanie tablicy
		cout<<CLEAR;
		for (int i=0; i<rozmiar; i++){
			// przesunięcie w celu wyrównania
			for (int j=0; j<((rozmiar-i)/2)-1; j++)
				cout<<" ";
			if (i%2!=0 && i!=rozmiar-1){
				cout<<" ";
			}

			for (int j=0; j<=i+1; j++){
				char okienko = Tablica_gry[i][j];
				if (okienko == 'b'){
					cout<<"o";
				}
				else if (okienko == 'n'){
					cout<<" ";
				}
				else if (okienko == 'p'){
					cout<<"^";
				}
			}
			cout<<"\n";
		}

		cout<<flush;
	


		//update gry (B -> nowa pozycja balla/kulki)
		for (int i=0; i<rozmiar; i++){
			for (int j=0; j<=i+1; j++){
				if (Tablica_gry[i][j]=='b'){
					Tablica_gry[i][j]='n';

					
					// kulka na linii poprzeczek
					if (i%2==0){
						Tablica_gry[i+1][j]='B';
					}
					else {
						int r = losuj(generator, 0,1);
						if (r){
							Tablica_gry[i+1][j+2]='B';
							pozycja = j+2;
						} else {
							Tablica_gry[i+1][j]='B';
							pozycja = j;
						}
					}
					// przypadek na końcu
					if (i==rozmiar-1){
						// #todo 
						gierka_trwa = false;
					}
				}
			}
		}

		// podmianka updatu pozycji
		for (int i=0; i<rozmiar; i++){
			for (int j=0; j<=i+1; j++){
				if (Tablica_gry[i][j]=='B'){
					Tablica_gry[i][j]='b';
				}
			}
		}


		//odświerzenie ekranu
		int timesleep;
		if (pozycja%2!=0){
			timesleep = losuj(generator,150,300);
		} else {
			timesleep = losuj(generator,200,550);
		}
		std::this_thread::sleep_for(chrono::milliseconds(timesleep));
	}

	

	if(pozycja <6 || pozycja>10){
		cout<<BOLD<<GREEN<<"\nMEGA BIG WIN!"<<RESET<<"\n";
		if(stawka>LIMIT/2){
			throw overflow_error("Wygrana przekracza limit.");
		}
		return stawka*max(pozycja, (rozmiar-pozycja)/2);
	}

	cout<<BOLD<<RED<<"\nspróbuj jeszcze raz!"<<RESET<<"\n";
	return 0;
}


int main(){
	Pieniadze bilans=0;

	// Wczytujemy bilans. Przy bledzie mozna poprawic plik i sprobowac ponownie.
	while(true){
		try{
			bilans=wczytajBilans();
			break;
		}
		catch (const exception& blad){
			cout<<RED<<blad.what()<<RESET<<"\nPopraw "<<PLIK<<" i naciśnij Enter (q = wyjście): ";
		}

		string odpowiedz;
		if (!getline(cin, odpowiedz) or odpowiedz=="q" or odpowiedz=="Q"){
			return 1;
		}
	}

	random_device zrodloLosowosci;
	mt19937_64 generator(zrodloLosowosci());

	cout<<CLEAR<<BOLD<<MAGENTA<<"=== Plinko Game by Szymon ==="<<RESET<<"\n";

	while (true){
		if(bilans<MIN_STAWKA){
			cout<<"\n"<<YELLOW<<"Zostało Ci za mało na minimalną stawkę. Bilans zostaje zresetowany do "<<BILANS_PO_RESECIE<<". Pozdrawiam."<<RESET<<"\n";
			bilans=BILANS_PO_RESECIE;
			try {
				zapiszBilans(bilans);
			}
			catch (const exception& blad) {
				cout<<RED<<"Nie udało się zapisać resetu: "<<blad.what()<<RESET<<'\n';
			}
		}
		try{
			Pieniadze stawka=wczytajStawke(bilans);
			if(stawka==0) break;

			// Gramy na kopii bilansu. Zmieniamy prawdziwy bilans dopiero po zapisie.
			Pieniadze nowyBilans=odejmij(bilans, stawka);
			Pieniadze wyplata=zagraj(stawka, generator);
			nowyBilans=dodaj(nowyBilans,wyplata);

			zapiszBilans(nowyBilans);
			bilans=nowyBilans;

			cout<<"Nowy bilans:"<<BOLD<<GREEN<<bilans<<RESET<<'\n';
		}
		catch (const overflow_error&){
			cout<<YELLOW<<"Bilans zostaje zresetowany do "<<BILANS_PO_RESECIE<<". Pozdrawiam."<<RESET<<"\n";
			bilans=BILANS_PO_RESECIE;
			try {
				zapiszBilans(bilans);
			}
			catch (const exception& blad) {
				cout<<RED<<"Nie udało się zapisać resetu: "<<blad.what()<<RESET<<'\n';
			}
		}
		catch (const exception& blad) {
			cout<<"\n"<<BOLD<<RED<<"Błąd: "<<RESET<<RED<<blad.what()<<RESET<<'\n';
			cout<<DIM<<"Runda anulowana. Spróbuj jeszcze raz."<<RESET<<"\n";
		}
	}

	cout<<"\n"<<BOLD<<"Koniec gry. Bilans: "<<GREEN<<bilans<<RESET<<'\n'; 
	return 0;
}