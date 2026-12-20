#include <iostream>
#include <fstream>
#include <string>
#include <random>
#include <stdexcept>

using namespace std;

bool soft17s = false;		//dealer behaviour
const int maxsplits = 4;	//max liczba splitow (powyzej 4 moze nie dzialac)
const int maxcardsinhand = 12; 	//max liczba cards in hand

using Pieniadze=unsigned long long;
const Pieniadze LIMIT=1000000000000ULL;
const Pieniadze MIN_STAWKA=10;
const Pieniadze BILANS_PO_RESECIE=1000;
const string PLIK="bilans.txt";

struct card{
	int rank;
	string suit; // string zamiast char bo unicode suit markers nie mieszcza sie w charze
};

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
    cout<<"Wybierz liczbę od "<<CYAN<<minimum<<RESET<<" do "<<CYAN<<maksimum<<RESET<<": ";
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
//koniec standardized funkcji

void instrukcje()
{
	cout<<CLEAR<<BOLD<<"--- ZASADY ---"<<RESET<<endl;
	cout<<"Cel: miec wiecej punktow niz krupier, ale nie wiecej niz 21."<<endl;
	cout<<"Karty 2-10 wg numeru, Walet/Krolowa/Krol = 10, As = 1 lub 11."<<endl;
	cout<<"H - dobierz karte"<<endl;
	cout<<"S - pas (stoisz)"<<endl;
	cout<<"D - double down: podwoj stawke i dobierz dokladnie jedna karte (tylko przy 2 kartach)"<<endl;
	cout<<"P - split: dwie karty tej samej rangi dzielisz na dwie rece (max "<<maxsplits<<" rece)"<<endl;
	cout<<"Po splicie asow dostajesz po jednej karcie i koniec."<<endl;
	cout<<"Blackjack (As + 10 w pierwszych dwoch kartach) placi w ratio 3:2."<<endl;
	if(soft17s)
		cout<<"Krupier dobiera do 17, takze na miekkim 17."<<endl;
	else
		cout<<"Krupier dobiera do 17 i staje na kazdym 17."<<endl;
}

int cardValue(card cardDrawn, bool isHard)
{
	if(cardDrawn.rank > 10)
		return 10;
	if(cardDrawn.rank == 1)
	{
		if(isHard)
			return 1;
		return 11;
	}
	return cardDrawn.rank;
}

//suma punktow, kazdy as liczony jako 1
int hardValue(card hand[], int count)
{
	int sum = 0;
	for(int i = 0; i < count; i++)
		sum += cardValue(hand[i], true);
	return sum;
}

//czy w rece jest chociaz jeden as
bool hasAce(card hand[], int count)
{
	for(int i = 0; i < count; i++)
	{
		if(hand[i].rank == 1)
			return true;
	}
	return false;
}

//reka miekka = jeden as moze liczyc sie jako 11 bez przekroczenia 21
bool isSoftHand(card hand[], int count)
{
	if(!hasAce(hand, count))
		return false;
	return hardValue(hand, count) + 10 <= 21;
}

//ostateczna wartosc reki
int handValue(card hand[], int count)
{
	int sum = hardValue(hand, count);
	if(isSoftHand(hand, count))
		sum += 10;
	return sum;
}

void makeDeck(card deck[])
{
	string suits[4] = {"\u2660", "\u2665", "\u2666", "\u2663"}; //spades,hearts,diamonds,clubs w unicode
	int i = 0;

	for(int s = 0; s < 4; s++)	//generowanie "deafultowej" talii kart (po kolei)
	{
		for(int r = 1; r <= 13; r++)
		{
			deck[i].rank = r;
			deck[i].suit = suits[s];
			i++;
		}
	}
}

void shuffleDeck(card deck[], int size, mt19937_64& generator)
{
	for(int i = size - 1; i>0; i--)
	{
		int j = losuj(generator,0,i);

		card temp = deck[i];
		deck[i] = deck[j];
		deck[j] = temp;
	}
}

void announceDraw(card cardTBA, int id, bool skipPerson, bool isShown, bool endline) // id: 0 = dealer | 1 = player
{
	string faceCards[3] = {"Walet", "Królowa", "Król"};

	if(isShown)
	{
		if(!skipPerson)
		{
			if(id == 0)
				cout<<"Krupier wylosował: ";
			else
				cout<<"Wylosowałaś(eś): ";
		}

		if(cardTBA.rank == 1)
			cout<<cardTBA.suit<<" As ";
		else
		{
			if(cardTBA.rank < 11)
				cout<<cardTBA.suit<<" "<<cardTBA.rank<<" ";
			else
				cout<<cardTBA.suit<<" "<<faceCards[cardTBA.rank%10 - 1]<<" ";
		}
	}
	else	//jezeli !isShown to zawsze krupier
	{
		if(!skipPerson)
			cout<<"Krupier wylosował: [?] ";
		else
			cout<<"[?] ";
	}

	if(endline)
		cout<<endl;
}

//wypisuje cala reke razem z punktami
void showHand(card hand[], int count, int id)
{
	for(int i = 0; i < count; i++)
	{
		if(i > 0)
			cout<<"| ";
		announceDraw(hand[i], id, true, true, false);
	}

	cout<<" ("<<handValue(hand, count)<<" pkt)"<<endl;
}

//dobiera karte z wierzchu talii do reki. nie rozwazamy co sie stanie jak deck sie skonczy, bo wyciagniecie calego decku jest matematycznie niemozliwe 1vs1, nawet przy czterech splitach
void drawCard(card deck[], int& currentCard, card hand[], int& count)
{
	hand[count] = deck[currentCard];
	count++;
	currentCard++;
}

//pyta gracza o ruch, az poda dozwolona litere
char nextMove(bool canDouble, bool canSplit)
{
	while(true)
	{
		cout<<CYAN<<"[H] dobierz  [S] pas";
		if(canDouble)
			cout<<"  [D] podwoj";
		if(canSplit)
			cout<<"  [P] split";
		cout<<RESET<<": ";

		string text;
		getline(cin, text);

		if(text == "H" || text == "h")
			return 'h';
		if(text == "S" || text == "s")
			return 's';
		if(canDouble && (text == "D" || text == "d"))
			return 'd';
		if(canSplit && (text == "P" || text == "p"))
			return 'p';

		cout<<"Niedozwolony ruch, spróbuj jeszcze raz."<<endl;
	}
}

//czy krupier musi dobrac kolejna karte
bool dealerShouldDraw(card hand[], int count)
{
	int value = handValue(hand, count);

	if(value < 17)
		return true;
	if(value == 17 && soft17s && isSoftHand(hand, count))
		return true;
	return false;
}

//porownuje jedna reke gracza z krupierem i zwraca wyplate za nia
Pieniadze settleHand(int playerValue, int dealerValue, Pieniadze bet)
{
	bool lost = false;
	bool won = false;

	if(playerValue > 21)				//bust gracza: przegrana nawet gdy krupier tez ma busta
		lost = true;
	else
	{
		if(dealerValue > 21)			//bust krupiera
			won = true;
		else
		{
			if(playerValue > dealerValue)
				won = true;
			else
			{
				if(playerValue < dealerValue)
					lost = true;
			}
		}
	}

	if(won)
	{
		cout<<BOLD<<GREEN<<"wygrana (+"<<bet<<")"<<RESET<<endl;
		return dodaj(bet, bet);					//zwrot stawki + wygrana
	}
	if(lost)
	{
		cout<<BOLD<<RED<<"przegrana (-"<<bet<<")"<<RESET<<endl;
		return 0;
	}
	cout<<YELLOW<<"remis"<<RESET<<endl;
	return bet;							//zwrot stawki
}

//rozgrywa jedna runde i zwraca wyplate
//stawka jest juz pobrana z bilansu. split i double pobieraja dodatkowe pieniadze z bilansu
Pieniadze zagraj(card deck[], Pieniadze stawka, Pieniadze& bilans)
{
	int currentCard = 0; //obecna karta do dobierania z deck

	//player values
	int playerCardCount[maxsplits] = {};
	card playerDeck[maxsplits][maxcardsinhand];
	Pieniadze handBet[maxsplits] = {};
	int handCount = 1;
	bool splitAces = false;

	//dealer values
	int dealerCardCount = 0;
	card dealerDeck[maxcardsinhand];

	handBet[0] = stawka;

	cout<<CLEAR;

	if(bilans == 0)
		cout<<BOLD<<YELLOW<<"AAAAAAAL-IN"<<RESET<<endl;
	

	//initial draw: gracz, krupier, gracz, krupier
	for(int i = 0; i < 2; i++)
	{
		drawCard(deck, currentCard, playerDeck[0], playerCardCount[0]);
		drawCard(deck, currentCard, dealerDeck, dealerCardCount);
	}

	cout<<endl<<"Krupier: ";
	announceDraw(dealerDeck[0], 0, true, true, false);
	cout<<"| ";
	announceDraw(dealerDeck[1], 0, true, false, false);
	cout<<" ("<<handValue(dealerDeck, 1)<<" + ? pkt)"<<endl;
	cout<<"Ty:      ";
	showHand(playerDeck[0], 2, 1);

	//sprawdzenie blackjackow
	bool playerBlackjack = (handValue(playerDeck[0], 2) == 21);
	bool dealerBlackjack = (handValue(dealerDeck, 2) == 21);

	if(playerBlackjack || dealerBlackjack)
	{
		cout<<"Karty krupiera: ";
		showHand(dealerDeck, 2, 0);

		if(playerBlackjack && dealerBlackjack)
		{
			cout<<YELLOW<<"Dwa blackjacki - remis."<<RESET<<endl;
			return stawka;
		}
		if(playerBlackjack)
		{
			cout<<GREEN<<BOLD<<"BLACKJACK! Wygrywasz 3:2."<<RESET<<endl;
			Pieniadze wygrana = stawka + stawka / 2;
			return dodaj(stawka, wygrana);
		}
		cout<<RED<<"Krupier ma blackjacka. Przegrywasz."<<RESET<<endl;
		return 0;
	}

	//tura gracza; handCount rosnie przy splicie, wiec petla obejmie tez nowe rece
	for(int h = 0; h < handCount; h++)
	{
		//reka powstala ze splitu ma na poczatku tylko jedna karte
		if(playerCardCount[h] == 1)
			drawCard(deck, currentCard, playerDeck[h], playerCardCount[h]);

		while(true)
		{
			cout<<"\n"<<BOLD<<"Ręka "<<h + 1<<"/"<<handCount<<" (stawka "<<handBet[h]<<"): "<<RESET;
			showHand(playerDeck[h], playerCardCount[h], 1);

			int value = handValue(playerDeck[h], playerCardCount[h]);

			if(value > 21)
			{
				cout<<RED<<"Fura! Przekroczone 21."<<RESET<<endl;
				break;
			}

			bool twoCards = (playerCardCount[h] == 2);
			bool enoughMoney = (bilans >= handBet[h]);
			bool canDouble = twoCards && enoughMoney;
			bool canSplit = false;
			if(canDouble && handCount < maxsplits)
				canSplit = (playerDeck[h][0].rank == playerDeck[h][1].rank);

			if(splitAces)
				break;		//po splicie asow nie ma dalszych ruchow
			if(value == 21)
				break;

			char move = nextMove(canDouble, canSplit);

			if(move == 's')
				break;

			if(move == 'h')
			{
				drawCard(deck, currentCard, playerDeck[h], playerCardCount[h]);
				announceDraw(playerDeck[h][playerCardCount[h] - 1], 1, false, true, true);
			}
			else
			{
				if(move == 'd')
				{
					bilans = odejmij(bilans, handBet[h]);
					handBet[h] = dodaj(handBet[h], handBet[h]);

					drawCard(deck, currentCard, playerDeck[h], playerCardCount[h]);
					announceDraw(playerDeck[h][playerCardCount[h] - 1], 1, false, true, true);
					showHand(playerDeck[h], playerCardCount[h], 1);
					break;
				}
				else
				{
					if(move == 'p')
					{
						bilans = odejmij(bilans, handBet[h]);
						handBet[handCount] = handBet[h];

						//druga karta przechodzi do nowej reki
						playerDeck[handCount][0] = playerDeck[h][1];
						playerCardCount[handCount] = 1;
						playerCardCount[h] = 1;
						handCount++;

						if(playerDeck[h][0].rank == 1)
							splitAces = true;

						drawCard(deck, currentCard, playerDeck[h], playerCardCount[h]);
					}
				}
			}
		}
	}

	//czy zostala jakas reka bez busta?
	bool anyAlive = false;
	for(int h = 0; h < handCount; h++)
	{
		if(handValue(playerDeck[h], playerCardCount[h]) <= 21)
			anyAlive = true;
	}

	//tura krupiera
	cout<<"\nKarty krupiera: ";
	showHand(dealerDeck, dealerCardCount, 0);

	if(anyAlive)
	{
		while(dealerShouldDraw(dealerDeck, dealerCardCount))
		{
			drawCard(deck, currentCard, dealerDeck, dealerCardCount);
			announceDraw(dealerDeck[dealerCardCount - 1], 0, false, true, true);
		}
		cout<<"Krupier kończy z: ";
		showHand(dealerDeck, dealerCardCount, 0);
	}

	//rozliczenie kazdej reki
	int dealerValue = handValue(dealerDeck, dealerCardCount);
	Pieniadze wyplata = 0;
	cout<<endl;

	for(int h = 0; h < handCount; h++)
	{
		int value = handValue(playerDeck[h], playerCardCount[h]);
		cout<<"Ręka "<<h + 1<<": ";
		Pieniadze zaReke = settleHand(value, dealerValue, handBet[h]);
		wyplata = dodaj(wyplata, zaReke);
	}

	return wyplata;
}

//menu startowe; zwraca false gdy gracz chce wyjsc
bool menu()
{
	while(true)
	{
		cout<<RESET<<BOLD<<GREEN<<"\nWitamy w grze Blackjack!"<<RESET<<endl;
		cout<<"[Enter] aby grac   |   [I] aby wyswietlic instrukcje gry   |   [S] aby zmienic soft17   |   [X] aby wyjsc"<<endl;

		string userInput;
		if(!getline(cin, userInput))	//getline, bo cin>> pomija sam Enter
			return false;

		if(userInput == "")
		{
			cout<<CLEAR;	//chowamy menu i instrukcje przed gra
			return true;
		}
		if(userInput == "X" || userInput == "x")
			return false;

		if(userInput == "S" || userInput == "s")
		{
			cout<<CLEAR;
			if(soft17s)
				cout<<"Soft17: krupier dobiera na miekkim 17"<<endl;
			else
				cout<<"Soft17: krupier staje na miekkim 17"<<endl;

			while(true)
			{
				cout<<"Zmienic? [y/n]: ";

				string answer;
				if(!getline(cin, answer))
					return false;

				if(answer == "y" || answer == "Y")
				{
					soft17s = !soft17s;		//przelacza true <-> false
					break;
				}
				if(answer == "n" || answer == "N")
					break;

				cout<<"Nieznany input, podaj ponownie!"<<endl;
			}

			cout<<CLEAR;
			continue;				//wraca na poczatek menu
		}

		if(userInput == "I" || userInput == "i")
			instrukcje();
		else
			cout<<"Nieznany input, podaj instrukcje ponownie!"<<endl;
	}
}

int main(){
	Pieniadze bilans=0;

	// Wczytujemy bilans. Przy bledzie mozna poprawic plik i sprobowac ponownie.
	while(1){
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

	card deck[52];
	makeDeck(deck);

	cout<<CLEAR<<BOLD<<"Blackjack"<<RESET<<endl;

	if(!menu()){
		cout<<endl<<CLEAR<<BOLD<<"Koniec gry. Bilans: "<<GREEN<<bilans<<RESET<<'\n';
		return 0;
	}

	while (1){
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
		
		shuffleDeck(deck, 52, generator);	//nowe tasowanie przed kazda runda
		
		try{
			Pieniadze stawka=wczytajStawke(bilans);
			if(stawka==0) break;

			// Gramy na kopii bilansu. Zmieniamy prawdziwy bilans dopiero po zapisie.
			Pieniadze nowyBilans=odejmij(bilans, stawka);
			Pieniadze wyplata=zagraj(deck, stawka, nowyBilans);
			nowyBilans=dodaj(nowyBilans,wyplata);

			zapiszBilans(nowyBilans);
			bilans=nowyBilans;

			cout<<"Nowy bilans: "<<BOLD<<GREEN<<bilans<<RESET<<endl;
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
