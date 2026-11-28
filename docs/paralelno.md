# Paralelna verzija korak po korak (TEST niz, 3 procesa)

Ovaj dokument se prikazuje direktno na GitHubu. Interaktivna verzija sa animacijom je [`paralelno.html`](paralelno.html) (preuzmi i otvori u pregledniku).

Pokretanje: `mpiexec -n 3 paralelno.exe test`. Očekivani rezultat: **dužina 7, početak 9**.

## Niz

| indeks | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| broj | 50 | 12 | 15 | 21 | 30 | 31 | 44 | 40 | 38 | −10 | −4 | 0 | 3 | 9 | 17 | 26 | 20 | 22 | 25 | 27 | 33 | 36 | 41 |

## Ideja

1. Niz se podijeli na 3 bloka, i svaki proces radi svoj blok. Podaci se ne šalju, jer svaki proces sam računa mjerenja.
2. **Rast pripada procesu u čijem bloku počinje.** Na početku bloka proces preskoči rep tuđeg rasta (`prviPocetak`), a svoj zadnji rast prati i preko granice.
3. U bloku radi **istu petlju kao serijska**. Jedina nova linija je `if (i >= b) break;`: kad bi novi rast počeo u tuđem bloku, stane.
4. Spajanje: `MPI_Allreduce` MAX daje dužinu, a `MPI_Reduce` MIN najmanji početak.

```mermaid
flowchart LR
    A["blok [a, b)"] --> B["prviPocetak:<br/>preskoči tuđi rep"]
    B --> C["serijska petlja od s<br/>(preko b dok raste)"]
    C --> D["Allreduce MAX<br/>dužina"]
    D --> E["Reduce MIN<br/>početak"]
```

## Korak 1: blokovi

| Proces | a = rank·n/size | b = (rank+1)·n/size | indeksi | brojevi |
|---|---|---|---|---|
| P0 | 0·23/3 = 0 | 1·23/3 = 7 | 0–6 | 50 12 15 21 30 31 44 |
| P1 | 1·23/3 = 7 | 2·23/3 = 15 | 7–14 | 40 38 −10 −4 0 3 9 17 |
| P2 | 2·23/3 = 15 | 3·23/3 = 23 | 15–22 | 26 20 22 25 27 33 36 41 |

## Korak 2 i 3: svaki proces

U stvarnosti tri procesa rade **istovremeno**. Ovdje ih gledamo jednog po jednog.

### P0: blok [0, 7)

**`prviPocetak`**

- `s == 0`: P0 nema lijevog susjeda, vraća **0**.

**Petlja** (ista kao serijska, od s)

Početak: prethodno = T[0] = 50, trenutni = (0, 1), rekord = (0, 1).

| i | x | x > prethodno? | šta se desi | trenutni | rekord |
|---|---|---|---|---|---|
| 1 | 12 | 12 > 50 ✘ | novi rast: (1, 1) | (1, 1) | (0, 1) |
| 2 | 15 | 15 > 12 ✔ | rast se nastavlja → 2 | (1, 2) | **(1, 2)** |
| 3 | 21 | 21 > 15 ✔ | rast se nastavlja → 3 | (1, 3) | **(1, 3)** |
| 4 | 30 | 30 > 21 ✔ | rast se nastavlja → 4 | (1, 4) | **(1, 4)** |
| 5 | 31 | 31 > 30 ✔ | rast se nastavlja → 5 | (1, 5) | **(1, 5)** |
| 6 | 44 | 44 > 31 ✔ | rast se nastavlja → 6 | (1, 6) | **(1, 6)** |
| 7 | 40 | 40 > 44 ✘ | i ≥ b (7 ≥ 7): novi rast bi počeo u tuđem bloku, **break** | (1, 6) | (1, 6) |

Rezultat P0: **najDuzina = 6, najPocetak = 1**

### P1: blok [7, 15)

**`prviPocetak`**

- prije = T[6] = 44, x = T[7] = 40
- 40 > 44? **ne**: tu počinje moj rast, vraća **7**

**Petlja** (ista kao serijska, od s)

Početak: prethodno = T[7] = 40, trenutni = (7, 1), rekord = (7, 1).

| i | x | x > prethodno? | šta se desi | trenutni | rekord |
|---|---|---|---|---|---|
| 8 | 38 | 38 > 40 ✘ | novi rast: (8, 1) | (8, 1) | (7, 1) |
| 9 | −10 | −10 > 38 ✘ | novi rast: (9, 1) | (9, 1) | (7, 1) |
| 10 | −4 | −4 > −10 ✔ | rast se nastavlja → 2 | (9, 2) | **(9, 2)** |
| 11 | 0 | 0 > −4 ✔ | rast se nastavlja → 3 | (9, 3) | **(9, 3)** |
| 12 | 3 | 3 > 0 ✔ | rast se nastavlja → 4 | (9, 4) | **(9, 4)** |
| 13 | 9 | 9 > 3 ✔ | rast se nastavlja → 5 | (9, 5) | **(9, 5)** |
| 14 | 17 | 17 > 9 ✔ | rast se nastavlja → 6 | (9, 6) | **(9, 6)** |
| 15 | 26 | 26 > 17 ✔ | rast se nastavlja → 7 (izvan mog bloka, ali rast je moj) | (9, 7) | **(9, 7)** |
| 16 | 20 | 20 > 26 ✘ | i ≥ b (16 ≥ 15): novi rast bi počeo u tuđem bloku, **break** | (9, 7) | (9, 7) |

Rezultat P1: **najDuzina = 7, najPocetak = 9**

### P2: blok [15, 23)

**`prviPocetak`**

- prije = T[14] = 17, x = T[15] = 26
- 26 > 17? **da**: T[15] je rep tuđeg rasta, s++ → 16
- prije = 26, x = T[16] = 20
- 20 > 26? **ne**: tu počinje moj rast, vraća **16**

**Petlja** (ista kao serijska, od s)

Početak: prethodno = T[16] = 20, trenutni = (16, 1), rekord = (16, 1).

| i | x | x > prethodno? | šta se desi | trenutni | rekord |
|---|---|---|---|---|---|
| 17 | 22 | 22 > 20 ✔ | rast se nastavlja → 2 | (16, 2) | **(16, 2)** |
| 18 | 25 | 25 > 22 ✔ | rast se nastavlja → 3 | (16, 3) | **(16, 3)** |
| 19 | 27 | 27 > 25 ✔ | rast se nastavlja → 4 | (16, 4) | **(16, 4)** |
| 20 | 33 | 33 > 27 ✔ | rast se nastavlja → 5 | (16, 5) | **(16, 5)** |
| 21 | 36 | 36 > 33 ✔ | rast se nastavlja → 6 | (16, 6) | **(16, 6)** |
| 22 | 41 | 41 > 36 ✔ | rast se nastavlja → 7 | (16, 7) | **(16, 7)** |
| | | | i = 23, kraj niza | (16, 7) | (16, 7) |

Rezultat P2: **najDuzina = 7, najPocetak = 16**

## Korak 4: najveća dužina

`MPI_Allreduce` MAX od (6, 7, 7) → **duzina = 7**, i to dobiju svi procesi.

## Korak 5: najmanji početak

| Proces | najDuzina == 7? | kandidat |
|---|---|---|
| P0 | ne | LLONG_MAX |
| P1 | da | 9 |
| P2 | da | 16 |

`MPI_Reduce` MIN na proces 0 → **pocetak = 9**.

## Korak 6 i 7: vrijeme i ispis

`MPI_Reduce` MAX vremena daje Tp (najsporiji proces). Proces 0 ispisuje:

```
p = 3, n = 23
Duzina = 7, pocetak = 9
Tp = ... s
```

## Zašto se rast 9…15 broji samo jednom

P1 je rast −10 … 26 pratio do indeksa 15, a to je blok P2. P2 je broj 26 (indeks 15) preskočio u `prviPocetak`, jer je 26 > 17. Svaki rast ima samo jednog vlasnika: proces kod kojeg je počeo.

## Kod

Iznad ovoga u fajlu stoje funkcije iz zadatka (`mix`, `broj_mjerenja`, `mjerenje`).

```cpp
#include <mpi.h>
#include <iostream>
#include <string>
#include <climits>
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

// Period pripada procesu u cijem bloku POCINJE.
// Ako niz na pocetku mog bloka jos raste, to je rep perioda koji je poceo lijevo:
// preskacem ga. Vraca indeks gdje pocinje moj prvi period.
long long prviPocetak(bool test, long long n, long long lo, long long hi)
{
    long long s = lo;
    if (s == 0) {
        return s;                              // P0 nema lijevog susjeda
    }
    int prije = dajMjerenje(test, s - 1, n);   // broj prije mog bloka
    int x = dajMjerenje(test, s, n);           // moj prvi broj
    while (x > prije) {                        // dok raste: tudji rep
        s++;
        if (s >= hi) {
            return hi;                         // cijeli blok je tudji rep
        }
        prije = x;
        x = dajMjerenje(test, s, n);
    }
    return s;
}

int main(int argc, char* argv[])
{
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    bool test = (argc > 1 && string(argv[1]) == "test");
    long long n;
    if (test) {
        n = 23;
    } else {
        n = broj_mjerenja(SEED);
    }

    MPI_Barrier(MPI_COMM_WORLD);
    double t0 = MPI_Wtime();

    // 1) Moj blok [a, b)
    long long a = rank * n / size;
    long long b = (rank + 1) * n / size;

    // 2) Preskoci tudji rep na pocetku bloka
    long long s = prviPocetak(test, n, a, b);

    // 3) Ista petlja kao u serijskoj verziji, samo od s
    long long najPocetak = LLONG_MAX;   // nemam period
    long long najDuzina = 0;

    if (s < b) {
        int prethodno = dajMjerenje(test, s, n);
        long long trenutniPocetak = s;
        long long trenutnaDuzina = 1;
        najPocetak = s;
        najDuzina = 1;

        for (long long i = s + 1; i < n; i++) {
            int x = dajMjerenje(test, i, n);
            if (x > prethodno) {
                trenutnaDuzina++;                // period se nastavlja
            } else {
                if (i >= b) {
                    break;                       // novi period bi poceo u tudjem bloku: stajem
                }
                trenutniPocetak = i;             // novi period pocinje kod mene
                trenutnaDuzina = 1;
            }
            if (trenutnaDuzina > najDuzina) {
                najDuzina = trenutnaDuzina;
                najPocetak = trenutniPocetak;
            }
            prethodno = x;
        }
    }

    // 4) Najveca duzina (svi procesi je dobiju)
    long long duzina = 0;
    MPI_Allreduce(&najDuzina, &duzina, 1, MPI_LONG_LONG, MPI_MAX, MPI_COMM_WORLD);

    // 5) Najmanji pocetak medju periodima te duzine
    long long kandidat;
    if (najDuzina == duzina) {
        kandidat = najPocetak;
    } else {
        kandidat = LLONG_MAX;                    // nemam period te duzine
    }
    long long pocetak = 0;
    MPI_Reduce(&kandidat, &pocetak, 1, MPI_LONG_LONG, MPI_MIN, 0, MPI_COMM_WORLD);

    // 6) Vrijeme najsporijeg procesa
    double mojeVrijeme = MPI_Wtime() - t0;
    double Tp = 0;
    MPI_Reduce(&mojeVrijeme, &Tp, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    // 7) Ispis
    if (rank == 0) {
        cout << "p = " << size << ", n = " << n << endl;
        cout << "Duzina = " << duzina << ", pocetak = " << pocetak << endl;
        cout << "Tp = " << Tp << " s" << endl;
    }

    MPI_Finalize();
    return 0;
}
```
