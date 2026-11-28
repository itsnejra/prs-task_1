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
