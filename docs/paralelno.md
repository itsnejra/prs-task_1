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

## Zašto se blokovi dijele baš ovako

```cpp
long long a = rank * n / size;
long long b = (rank + 1) * n / size;
```

1. **Uzastopni brojevi.** Rast traži brojeve jedan za drugim, pa svaki proces dobije neprekidan komad niza. Ciklička podjela (proces r uzima r, r+p, r+2p …) ne bi radila, jer proces ne bi vidio susjedne brojeve.
2. **Bez rupa i preklapanja.** `b` jednog procesa je tačno `a` sljedećeg, a zadnji `b` je n. Svaki indeks ima tačno jednog vlasnika.
3. **Skoro jednaki blokovi.** Razlikuju se najviše za 1, pa svi procesi imaju isto posla i završe skoro u isto vrijeme.
4. **Radi kad n nije djeljiv sa p.** Prvo se množi, pa dijeli. Da je obrnuto (`rank * (n / size)`), sa n = 23 i p = 8 bi bilo n / size = 2, pa bi P0–P6 dobili po 2 broja, a P7 čak 9.

| p = 8 | P0 | P1 | P2 | P3 | P4 | P5 | P6 | P7 |
|---|---|---|---|---|---|---|---|---|
| indeksi | 0–1 | 2–4 | 5–7 | 8–10 | 11–13 | 14–16 | 17–19 | 20–22 |
| brojeva | 2 | 3 | 3 | 3 | 3 | 3 | 3 | 3 |

## Rep, detaljno

### Šta je rep

Rast može početi u jednom bloku i nastaviti se u sljedećem. Dio rasta koji je prešao u tuđi blok zove se **rep**.

```
          blok P1                  |      blok P2
indeks:  9   10  11  12  13  14   |  15   16  17 ...
broj:   −10  −4   0   3   9  17   |  26   20  22 ...
         └────── rast počinje na 9 ───┘
                                   |  rep
```

### Zašto je rep problem

Bez posebnog pravila bi P2 krenuo od 15 i „našao“ rast koji počinje na 15. Takav rast ne postoji: niz je rastao i prije 15 (17 < 26), pa rast stvarno počinje na 9. Dobio bi se pogrešan početak, a isti rast bi se brojao dva puta, jednom kod P1 i jednom kod P2.

Još jasnije sa 2 procesa, gdje je granica na 11:

```
          blok P0              |        blok P1
indeks:  ...  9   10           |  11  12  13  14  15  16
broj:    ... −10  −4           |   0   3   9  17  26  20
```

Bez preskakanja bi P1 prijavio rast `0 3 9 17 26` sa početkom **11** i dužinom 5. To nije pravi rast, nego kraj rasta koji počinje na 9.

### Pravilo

**Rast pripada procesu u čijem bloku POČINJE.**

- **Vlasnik** (proces gdje rast počinje) prati rast do kraja, i preko granice svog bloka.
- **Ostali** procesi na početku svog bloka preskoče taj nastavak.

Tako svaki rast ima tačno jednog vlasnika i broji se tačno jednom.

### Kako proces prepozna rep

Uporedi svoj prvi broj sa **zadnjim brojem prije svog bloka**:

- ako je veći, niz raste preko granice, pa je to rep i preskače se;
- ako nije veći, tu je pad, i od tog mjesta počinje njegov rast.

To radi `prviPocetak`:

```cpp
int prije = dajMjerenje(test, s - 1, n);   // zadnji broj prije mog bloka
int x = dajMjerenje(test, s, n);           // moj prvi broj
while (x > prije) {                        // dok raste: tudji rep
    s++;
    if (s >= hi) {
        return hi;                         // cijeli blok je tudji rep
    }
    prije = x;
    x = dajMjerenje(test, s, n);
}
return s;                                  // ovdje pocinje moj prvi rast
```

Proces smije pročitati `s - 1`, iako nije u njegovom bloku: `mjerenje(i)` može izračunati bilo ko, za bilo koji indeks, pa poruka od susjeda ne treba.

### Tri slučaja

**1. Nema repa** (P1 sa 3 procesa):

| prije = T[6] | x = T[7] | x > prije? | rezultat |
|---|---|---|---|
| 44 | 40 | ne | vraća **7**: kreće od početka bloka |

**2. Rep na dijelu bloka** (P2 sa 3 procesa):

| s | prije | x | x > prije? | šta se desi |
|---|---|---|---|---|
| 15 | T[14] = 17 | T[15] = 26 | da | 26 je rep, s++ |
| 16 | 26 | T[16] = 20 | ne | vraća **16** |

**3. Cijeli blok je rep** (P4 sa 8 procesa, blok 11–13):

| s | prije | x | x > prije? | šta se desi |
|---|---|---|---|---|
| 11 | T[10] = −4 | T[11] = 0 | da | rep, s++ |
| 12 | 0 | T[12] = 3 | da | rep, s++ |
| 13 | 3 | T[13] = 9 | da | rep, s++ |
| 14 | | | | s ≥ hi, vraća **hi = 14** |

U trećem slučaju je `s == b`, pa se `if (s < b)` ne izvrši. Proces ostaje sa `najDuzina = 0`, i u spajanju šalje `LLONG_MAX`, pa ne utiče na rezultat.

### Kako vlasnik prati rep

U petlji vlasnik ide i preko svoje granice `b` dok niz raste, a staje tek kad bi **novi** rast počeo u tuđem bloku:

```cpp
if (x > prethodno) {
    trenutnaDuzina++;                // rast se nastavlja, i kad je i >= b
} else {
    if (i >= b) {
        break;                       // novi rast bi poceo u tudjem bloku: stajem
    }
    trenutniPocetak = i;
    trenutnaDuzina = 1;
}
```

Sa 3 procesa P1 ide do 15 (broj 26, blok P2), a staje na 16, jer je tu pad (20 < 26) i 16 ≥ b = 15.

### Rep kroz više blokova

Rep može proći i kroz nekoliko blokova. Sa 8 procesa:

| Proces | blok | brojevi | uloga |
|---|---|---|---|
| P3 | 8–10 | 38 −10 −4 | **vlasnik**: rast počinje na 9, P3 ga prati do 15 |
| P4 | 11–13 | 0 3 9 | cijeli blok je rep, ne radi ništa |
| P5 | 14–16 | 17 26 20 | 17 i 26 su rep, kreće od 16 (svoj rast 20 … 41) |
| P6 | 17–19 | 22 25 27 | cijeli blok je rep rasta od 16 |
| P7 | 20–22 | 33 36 41 | cijeli blok je rep rasta od 16 |

Rezultat je opet 7 / 9: vlasnici su P3 (početak 9) i P5 (početak 16), a MIN bira 9.

### Zašto se ništa ne izgubi i ništa ne broji dva puta

- Na svakoj granici tačno jedan proces broji rast koji je preko nje prešao: onaj lijevo, kod kojeg je rast počeo.
- Proces desno preskače samo brojeve koji rastu od granice, a to su upravo brojevi koje vlasnik prati.
- Čim dođe pad, desni proces kreće sa svojim rastom, a vlasnik staje (`break`).

## MAX, MIN i LLONG_MAX

| U kodu | Šta znači | Zašto |
|---|---|---|
| `MPI_Allreduce(…, MPI_MAX, …)` za dužinu | najveća `najDuzina` od svih procesa, dobiju je **svi** | svaki proces treba uporediti svoju dužinu sa najvećom |
| `MPI_Reduce(…, MPI_MIN, 0, …)` za početak | najmanji kandidat, dobije ga **proces 0** | kod jednakih dužina pobjeđuje manji početak, a ispisuje samo proces 0 |
| `MPI_Reduce(…, MPI_MAX, 0, …)` za vrijeme | najduže vrijeme | program je gotov kad završi najsporiji proces |
| `LLONG_MAX` | najveći `long long` (≈ 9,2·10¹⁸) | znači „nemam period te dužine“ i nikad ne pobijedi u MIN |

## Pokretanje i rezultati

```
mpiexec -n 3 .\ConsoleApplication1.exe test    → Duzina = 7, pocetak = 9
mpiexec -n 8 .\ConsoleApplication1.exe         → Duzina = 46, pocetak = 25000006
```

Broj procesa nije fiksan: program ga dobije sa `MPI_Comm_size`, a blokovi se računaju prema njemu. Radi za svako p od 1 do 8.

Izmjereno u Debugu (serijska T₁ = 1,327 s):

| p | Tₚ | S = T₁ / Tₚ | E = S / p |
|---|---|---|---|
| 1 | 1,326 s | 1,00 | 1,00 |
| 2 | 0,633 s | 2,10 | 1,05 |
| 4 | 0,327 s | 4,05 | 1,01 |
| 8 | 0,165 s | 8,03 | 1,00 |

Ubrzanje je skoro idealno, jer procesi rade nezavisno, a na kraju se razmijene samo 3 broja.

## Pitanja i odgovori

| Pitanje | Odgovor |
|---|---|
| Šta je rep? | Nastavak rasta koji je počeo u lijevom bloku |
| Zašto se rep preskače? | Da se rast ne broji dva puta i da se ne dobije pogrešan početak |
| Kako proces zna da je rep? | Prvi broj bloka je veći od zadnjeg broja prije bloka |
| Kako zna broj prije bloka? | Sam ga izračuna sa `mjerenje(a − 1)` |
| Ko broji rast koji prelazi granicu? | Proces kod kojeg je rast počeo: on ga prati preko granice |
| Zašto `break` samo u `else`? | `else` je pad, tu počinje novi rast. Ako je i ≥ b, taj rast nije moj |
| Šta ako je cijeli blok rep? | `prviPocetak` vrati b, proces ne traži ništa i šalje LLONG_MAX |
| Zašto ne pripada bloku gdje završava? | Ispisuje se početak. Ko ima početak, zna tačan indeks i samo prati rast dok traje |
| Zašto se podaci ne šalju? | Svaki proces sam izračuna mjerenja, a slanje 50 miliona brojeva bi trajalo duže |
| Zašto Allreduce za dužinu, a Reduce za početak? | Dužinu treba svaki proces za poređenje, početak samo proces 0 za ispis |
| Zašto `MPI_Barrier` prije `MPI_Wtime`? | Da svi procesi počnu mjeriti u istom trenutku |
| Je li broj procesa fiksan? | Nije, dobija se sa `MPI_Comm_size` iz `mpiexec -n p` |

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
