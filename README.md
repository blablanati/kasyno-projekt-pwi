# Kasyno (C++ + Bash)

Zestaw mini-gier konsolowych. Każda gra to osobny program w C++, a całość spina menu napisane w Bashu (`menu.sh`). Bilans gracza jest zapisywany w pliku `bilans.txt`.

## Spis treści

1. [Kompilacja i uruchomienie](#kompilacja-i-uruchomienie)
2. [Szablon gry](#szablon-gry)
3. [Funkcje pomocnicze](#funkcje-pomocnicze)
4. [Funkcja gry](#funkcja-gry)
5. [Funkcja główna](#funkcja-główna)
6. [Menu (Bash)](#menu-bash)
7. [Gry i autorzy](#gry-i-autorzy)
8. [To do](#to-do)
9. [Do omówienia](#do-omówienia)

---

## Kompilacja i uruchomienie

Lokalnie używamy tego polecenia:

```bash
g++ -O3 -DVSC_DEBUG -Wall -Wextra -pedantic -std=c++20 \
    -fsanitize=undefined,address -fno-sanitize-recover=all \
    -Wshadow -Wmaybe-uninitialized -Wsign-conversion -Wconversion \
    -Wfloat-equal -Wformat=2 -Wcast-qual -Wcast-align -Wlogical-op \
    -Wshift-overflow=2 -Wduplicated-cond -fstack-protector \
    -Wno-unused-result -Wno-sign-conversion \
    program.cpp -o Executable && ./Executable
```

Jeżeli program się nie kompiluje, to albo instalujecie `libasan` i `libubsan`, albo usuwacie flagę `-fsanitize=...`. Kompilacja docelowa nie będzie oczywiście nazywała się Executable, ale na potrzeby lokalnego uruchomienia unikamy literówek i starych wersji programu.

---

## Szablon gry

Wzór programu znajduje się w pliku [`szablon.cpp`](szablon.cpp). Każda nowa gra powinna zachować tę samą strukturę(w miarę możliwości): funkcje pomocnicze, jedna funkcja z mechaniką gry i `main()` obsługujące bilans oraz wyjątki.

Stałe w szablonie:

| Stała | Znaczenie |
|---|---|
| `Pieniadze` | alias na `unsigned long long` |
| `LIMIT` | maksymalna ilość pieniędzy (`1e12`) |
| `MIN_STAWKA` | minimalna stawka (`10`) |
| `BILANS_PO_RESECIE` | bilans po resecie (`1000`) |
| `PLIK` | plik z bilansem (`bilans.txt`) |

---

## Funkcje pomocnicze

1. `dodaj(Pieniadze a, Pieniadze b)` – dodaje dwie kwoty pieniędzy i sprawdza, czy wynik nie przekroczy ustalonego limitu.
2. `odejmij(Pieniadze a, Pieniadze b)` – odejmuje jedną kwotę od drugiej i sprawdza, czy dostępne środki są wystarczające.
3. `tekstNaLiczbe(const string& tekst)` – sprawdza, czy podany tekst zawiera poprawną liczbę całkowitą, a następnie zamienia go na typ `Pieniadze`.
4. `wczytajBilans()` – odczytuje aktualny bilans gracza z pliku `bilans.txt` i sprawdza jego poprawność.
5. `zapiszBilans(Pieniadze bilans)` – zapisuje aktualny bilans gracza do pliku `bilans.txt`.
6. `wczytajStawke(Pieniadze bilans)` – pobiera od gracza wysokość stawki i sprawdza, czy spełnia ona wymagania.
7. `losuj(mt19937_64& generator, int minimum, int maksimum)` – losuje liczbę z podanego zakresu przy użyciu generatora liczb pseudolosowych.
8. `wczytajLiczbe(int minimum, int maksimum)` – pobiera od gracza liczbę i sprawdza, czy mieści się ona w określonym zakresie.

## Funkcja gry

9. `zagraj(Pieniadze stawka, mt19937_64& generator)` – realizuje grę w orła i reszkę. **Tutaj piszemy mechanikę gry.**

## Funkcja główna

10. `main()` – odpowiada za uruchomienie programu, wczytanie bilansu, utworzenie generatora losowego, obsługę kolejnych rund, zapisywanie wyników i obsługę wyjątków.

---

## Menu (Bash)

Menu główne jest w osobnym pliku [`menu.sh`](menu.sh). Tworzy `bilans.txt` (z bilansem `1000`), jeśli jeszcze nie istnieje, wyświetla bilans i listę gier, a następnie uruchamia wybraną grę (na razie `./szablon`, czyli orzeł i reszka).

Uruchomienie:

```bash
chmod +x menu.sh
./menu.sh
```

---

## Gry i autorzy

| Gra | Autor |
|---|---|
| Orzeł i reszka(szablon) | Natalia |
| Blackjack / oczko | S_Ostalecki |
| Poker | Krystian |
| Plinko | Szymon |
| Ruletka | Krysia |
| Sloty | Paulina |

---

## To do

- [ ] Plik kompilujący (NM)
- [ ] Dodatkowy review szablonu (MG)
- [ ] Blackjack (SO)
- [ ] Poker (Krystian)
- [ ] Plinko (Szymon1)
- [ ] Ruletka (Krysia)
- [ ] Sloty (Paulina)

---

## Do omówienia




