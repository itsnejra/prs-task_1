# Serijska verzija korak po korak (TEST niz)

Ovaj dokument se prikazuje direktno na GitHubu. Interaktivna verzija sa animacijom je [`serijski.html`](serijski.html) (preuzmi i otvori u pregledniku).

## Niz

| indeks | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| broj | 50 | 12 | 15 | 21 | 30 | 31 | 44 | 40 | 38 | −10 | −4 | 0 | 3 | 9 | 17 | 26 | 20 | 22 | 25 | 27 | 33 | 36 | 41 |

Očekivani rezultat: **dužina 7, početak 9**.

## Ideja

Jednom prolazim kroz sva mjerenja i pamtim:
- **trenutni rast** (početak, dužina): rast koji upravo traje,
- **rekord** (početak, dužina): najduži do sada.

Ako je broj veći od prethodnog, trenutni rast se produži za 1. Ako nije, novi rast počinje tu. Kad je trenutni **strogo duži** od rekorda, postaje rekord, pa kod jednakih dužina ostaje raniji početak.

## Početak

`prethodno = T[0] = 50`, trenutni = (0, 1), rekord = (0, 1).

## Petlja, svaki korak

| i | x = T[i] | x > prethodno? | šta se desi | trenutni (poč, duž) | rekord (poč, duž) |
|---|---|---|---|---|---|
| 1 | 12 | 12 > 50 ✘ | novi rast: (1, 1) | (1, 1) | (0, 1) |
| 2 | 15 | 15 > 50 ✘ | novi rast: (2, 1) | (2, 1) | (0, 1) |
| 3 | 21 | 21 > 50 ✘ | novi rast: (3, 1) | (3, 1) | (0, 1) |
| 4 | 30 | 30 > 50 ✘ | novi rast: (4, 1) | (4, 1) | (0, 1) |
| 5 | 31 | 31 > 50 ✘ | novi rast: (5, 1) | (5, 1) | (0, 1) |
| 6 | 44 | 44 > 50 ✘ | novi rast: (6, 1) | (6, 1) | (0, 1) |
| 7 | 40 | 40 > 50 ✘ | novi rast: (7, 1) | (7, 1) | (0, 1) |
| 8 | 38 | 38 > 50 ✘ | novi rast: (8, 1) | (8, 1) | (0, 1) |
| 9 | −10 | −10 > 50 ✘ | novi rast: (9, 1) | (9, 1) | (0, 1) |
| 10 | −4 | −4 > 50 ✘ | novi rast: (10, 1) | (10, 1) | (0, 1) |
| 11 | 0 | 0 > 50 ✘ | novi rast: (11, 1) | (11, 1) | (0, 1) |
| 12 | 3 | 3 > 50 ✘ | novi rast: (12, 1) | (12, 1) | (0, 1) |
| 13 | 9 | 9 > 50 ✘ | novi rast: (13, 1) | (13, 1) | (0, 1) |
| 14 | 17 | 17 > 50 ✘ | novi rast: (14, 1) | (14, 1) | (0, 1) |
| 15 | 26 | 26 > 50 ✘ | novi rast: (15, 1) | (15, 1) | (0, 1) |
| 16 | 20 | 20 > 50 ✘ | novi rast: (16, 1) | (16, 1) | (0, 1) |
| 17 | 22 | 22 > 50 ✘ | novi rast: (17, 1) | (17, 1) | (0, 1) |
| 18 | 25 | 25 > 50 ✘ | novi rast: (18, 1) | (18, 1) | (0, 1) |
| 19 | 27 | 27 > 50 ✘ | novi rast: (19, 1) | (19, 1) | (0, 1) |
| 20 | 33 | 33 > 50 ✘ | novi rast: (20, 1) | (20, 1) | (0, 1) |
| 21 | 36 | 36 > 50 ✘ | novi rast: (21, 1) | (21, 1) | (0, 1) |
| 22 | 41 | 41 > 50 ✘ | novi rast: (22, 1) | (22, 1) | (0, 1) |

Na i = 22 rast od 16 dostigne dužinu 7, ali `7 > 7` nije tačno, pa rekord ostaje **(9, 7)**.

## Ispis

```
n = 23
Duzina = 7, pocetak = 9
```

## Kod liniju po liniju

```cpp
bool test = (argc > 1 && string(argv[1]) == "test");
```
Provjerava da li je program pokrenut sa riječi `test` (`Serijski.exe test`). `argc` je broj riječi u komandi, a `argv[1]` je prva riječ iza imena programa. Ako je `test`, koristi se mali TEST niz, inače prava mjerenja.

```cpp
long long n;
if (test) {
    n = 23;
} else {
    n = broj_mjerenja(SEED);
}
```
`n` je broj mjerenja: 23 za test, a za prava mjerenja ga daje funkcija iz zadatka (50.000.039 za seed 136). Tip je `long long` jer obični `int` ide samo do oko 2 milijarde, a i proizvodi kao `rank * n` u paralelnoj verziji mogu biti veliki.

```cpp
auto t0 = chrono::steady_clock::now();
```
Pamti trenutak početka, da se na kraju izračuna koliko je trajalo. `steady_clock` je sat koji uvijek ide naprijed (ne mijenja se ako neko pomjeri sat na računaru).

```cpp
int prethodno = dajMjerenje(test, 0, n);
long long trenutniPocetak = 0, trenutnaDuzina = 1;
long long najPocetak = 0, najDuzina = 1;
```
Prvo mjerenje je samo za sebe rast dužine 1. Zato i trenutni rast i rekord počinju kao (0, 1).

```cpp
for (long long i = 1; i < n; i++) {
    int x = dajMjerenje(test, i, n);
```
Ide od drugog mjerenja (i = 1) do zadnjeg. `x` je trenutni broj, a `prethodno` broj prije njega.

```cpp
    if (x > prethodno) {
        trenutnaDuzina++;
    } else {
        trenutniPocetak = i;
        trenutnaDuzina = 1;
    }
```
- Ako je `x` **strogo veći** od prethodnog, rast se nastavlja i dužina se poveća za 1.
- Ako nije (manji ili **jednak**), rast je prekinut i novi rast počinje na `i`, sa dužinom 1. Jednak broj prekida rast jer zadatak traži **strogo** veće.

```cpp
    if (trenutnaDuzina > najDuzina) {
        najDuzina = trenutnaDuzina;
        najPocetak = trenutniPocetak;
    }
```
Ako je trenutni rast duži od rekorda, on postaje novi rekord. Poređenje je `>`, a ne `>=`: kad je jednako dug, rekord ostaje stari, a on je počeo **ranije**. Tako je ispunjeno pravilo „kod jednakih dužina manji početak“.

```cpp
    prethodno = x;
}
```
Trenutni broj postaje „prethodni“ za sljedeći krug petlje.

```cpp
double T1 = chrono::duration<double>(chrono::steady_clock::now() - t0).count();
```
Razlika između kraja i početka, u sekundama. To je **T₁**, koje se koristi za ubrzanje S = T₁ / Tₚ.

## Pokretanje

```
.\Serijski.exe test     → Duzina = 7, pocetak = 9
.\Serijski.exe          → Duzina = 46, pocetak = 25000006, T1 ≈ 1,33 s (Debug)
```

Vrijeme na test nizu (npr. `5e-07` = 0,0000005 s) se ne gleda, jer je niz premali.

## Pitanja i odgovori

| Pitanje | Odgovor |
|---|---|
| Zašto `>`, a ne `>=` kod rekorda? | Da kod jednakih dužina ostane raniji početak |
| Zašto `>` kod poređenja sa prethodnim? | Zadatak traži strogo rastući niz: jednak broj prekida rast |
| Šta ako su svi brojevi jednaki? | Svaki je rast dužine 1, rekord ostaje (0, 1) |
| Šta ako niz cijelo vrijeme raste? | Rekord je (0, n) |
| Koliko puta se poziva `mjerenje`? | Tačno n puta: svako mjerenje jednom |
| Zašto je ovo Dio 1? | Zadatak traži serijsku verziju koja prolazi kroz sva mjerenja, da se dobije T₁ |
| Zašto se ne pamti cijeli niz? | Ne treba: dovoljni su prethodni broj, trenutni rast i rekord. Tako program koristi par varijabli umjesto 200 MB memorije |
| Šta je `long long`? | Cijeli broj do oko 9·10¹⁸, za indekse i dužine kod velikog n |

## Kod

Iznad ovoga u fajlu stoje funkcije iz zadatka (`mix`, `broj_mjerenja`, `mjerenje`).

```cpp
#include <iostream>
#include <string>
#include <chrono>
using namespace std;

const int SEED = 136;   // zadnje 4 cifre broja indeksa

const int TEST[23] = { 50, 12, 15, 21, 30, 31, 44, 40, 38, -10, -4,
                       0, 3, 9, 17, 26, 20, 22, 25, 27, 33, 36, 41 };

// Vraca i-to mjerenje: iz test niza ili iz funkcije iz zadatka.
int dajMjerenje(bool test, long long i, long long n)
{
    if (test) {
        return TEST[i];
    } else {
        return mjerenje(i, n, SEED);
    }
}

int main(int argc, char* argv[])
{
    // Da li je program pokrenut sa "test"?
    bool test = (argc > 1 && string(argv[1]) == "test");

    // Koliko ima mjerenja
    long long n;
    if (test) {
        n = 23;                       // test niz ima 23 mjerenja
    } else {
        n = broj_mjerenja(SEED);      // prava mjerenja, oko 50 miliona
    }

    auto t0 = chrono::steady_clock::now();      // pocetak mjerenja vremena

    int prethodno = dajMjerenje(test, 0, n);    // prvo mjerenje
    long long trenutniPocetak = 0, trenutnaDuzina = 1;   // rast koji upravo traje
    long long najPocetak = 0, najDuzina = 1;             // rekord do sada

    for (long long i = 1; i < n; i++) {
        int x = dajMjerenje(test, i, n);        // i-to mjerenje
        if (x > prethodno) {
            trenutnaDuzina++;                   // raste: brojac + 1
        } else {
            trenutniPocetak = i;                // ne raste: novi rast pocinje ovdje
            trenutnaDuzina = 1;
        }
        if (trenutnaDuzina > najDuzina) {       // novi rekord (strogo vece: kod jednakih ostaje raniji)
            najDuzina = trenutnaDuzina;
            najPocetak = trenutniPocetak;
        }
        prethodno = x;
    }

    double T1 = chrono::duration<double>(chrono::steady_clock::now() - t0).count();

    cout << "n = " << n << endl;
    cout << "Duzina = " << najDuzina << ", pocetak = " << najPocetak << endl;
    cout << "T1 = " << T1 << " s" << endl;
    return 0;
}
```
