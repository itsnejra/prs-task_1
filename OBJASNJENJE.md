# Objašnjenje programa: najduži period rasta (MPI)

Ovaj dokument prolazi kroz cijeli program, od pokretanja do ispisa. Uz svaki dio je kod, objašnjenje i primjer na test nizu iz zadatka.

Korak po korak direktno na GitHubu: [`docs/serijski.md`](docs/serijski.md) i [`docs/paralelno.md`](docs/paralelno.md). Interaktivni prikazi (preuzmi i otvori u pregledniku): serijska verzija liniju po liniju [`docs/serijski.html`](docs/serijski.html), paralelna verzija korak po korak [`docs/paralelno.html`](docs/paralelno.html).

## Sadržaj

1. [Zadatak ukratko](#1-zadatak-ukratko)
2. [Pregled programa](#2-pregled-programa)
3. [Podaci: black box funkcije](#3-podaci-black-box-funkcije)
4. [Serijska verzija](#4-serijska-verzija)
5. [Paralelna verzija, dio po dio](#5-paralelna-verzija-dio-po-dio)
6. [Cijeli primjer: test niz sa 3 procesa](#6-cijeli-primjer-test-niz-sa-3-procesa)
7. [Zašto je rješenje tačno](#7-zašto-je-rješenje-tačno)
8. [Rezultati i ubrzanje](#8-rezultati-i-ubrzanje)
9. [Može li bolje?](#9-može-li-bolje)
10. [Pitanja i odgovori](#10-pitanja-i-odgovori)

---

## 1. Zadatak ukratko

Imamo n mjerenja temperature (oko 50 miliona). Tražimo **najduži niz uzastopnih mjerenja u kojem je svako strogo veće od prethodnog**, i ispisujemo njegovu **dužinu** i **početak**. Kod jednakih dužina pobjeđuje manji početak. Jedno mjerenje samo za sebe je period dužine 1.

Test niz (23 mjerenja):

| indeks | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 | 16 | 17 | 18 | 19 | 20 | 21 | 22 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| mjerenje | 50 | 12 | 15 | 21 | 30 | 31 | 44 | 40 | 38 | −10 | −4 | 0 | 3 | 9 | 17 | 26 | 20 | 22 | 25 | 27 | 33 | 36 | 41 |

U njemu postoje dva perioda dužine 7: od indeksa 9 (−10 … 26) i od indeksa 16 (20 … 41). Pobjeđuje raniji, pa je rezultat **dužina 7, početak 9**.

---

## 2. Pregled programa

```mermaid
flowchart TD
    A["MPI_Init, rank, size"] --> B["n = broj_mjerenja(SEED)<br/>ili 23 za test"]
    B --> C["MPI_Barrier, t0 = MPI_Wtime()"]
    C --> D["Moj blok [a, b)<br/>a = rank·n/size, b = (rank+1)·n/size"]
    D --> E["prviPocetak: preskoči rep<br/>perioda koji je počeo lijevo"]
    E --> F["Serijska petlja od s<br/>(preko granice b dok niz raste)"]
    F --> G["MPI_Allreduce MAX:<br/>najveća dužina"]
    G --> H["kandidat = moj početak<br/>ili LLONG_MAX"]
    H --> I["MPI_Reduce MIN na procesu 0:<br/>najmanji početak"]
    I --> J["MPI_Reduce MAX vremena"]
    J --> K["Proces 0 ispisuje,<br/>MPI_Finalize"]
```

Ukratko:

1. **Svako svoj komad.** Niz se dijeli na p blokova. Podaci se ne šalju, jer svaki proces može sam izračunati bilo koje mjerenje.
2. **Period pripada bloku u kojem počinje.** Tako se svaki period broji tačno jednom.
3. **Ista petlja kao serijska.** Svaki proces u svom bloku traži najduži period.
4. **Spajanje.** MAX dužine, pa MIN početka.

---

## 3. Podaci: black box funkcije

```cpp
long long broj_mjerenja(int seed);                 // vraća n (oko 50 miliona)
int mjerenje(long long i, long long n, int seed);  // vraća i-to mjerenje
```

Funkcije su kopirane iz zadatka bez izmjena. Najbitnije svojstvo: `mjerenje` je **čista funkcija**. Za isti `(i, n, seed)` uvijek vraća isti broj, i ne zavisi od toga ko je i kada poziva.

Posljedica: **svaki proces može sam izračunati bilo koje mjerenje**. Niz od 50 miliona vrijednosti zato nigdje ne postoji u memoriji i ne šalje se porukama.

U oba programa se mjerenje dobija preko male funkcije `dajMjerenje`:

```cpp
int dajMjerenje(bool test, long long i, long long n)
{
    if (test) {
        return TEST[i];
    } else {
        return mjerenje(i, n, SEED);
    }
}
```

---

## 4. Serijska verzija

Serijska verzija (`serijski.cpp`) prolazi kroz **sva** mjerenja, kako zadatak traži za Dio 1. Interaktivni prikaz liniju po liniju: [`docs/serijski.html`](docs/serijski.html).

```cpp
int dajMjerenje(bool test, long long i, long long n)
{
    if (test) {
        return TEST[i];
    } else {
        return mjerenje(i, n, SEED);
    }
}
```

`dajMjerenje` vraća i-to mjerenje: iz test niza ili iz funkcije iz zadatka.

```cpp
int prethodno = dajMjerenje(test, 0, n);             // prvo mjerenje
long long trenutniPocetak = 0, trenutnaDuzina = 1;   // rast koji upravo traje
long long najPocetak = 0, najDuzina = 1;             // rekord do sada

for (long long i = 1; i < n; i++) {
    int x = dajMjerenje(test, i, n);
    if (x > prethodno) {
        trenutnaDuzina++;                   // raste: brojač + 1
    } else {
        trenutniPocetak = i;                // ne raste: novi rast počinje ovdje
        trenutnaDuzina = 1;
    }
    if (trenutnaDuzina > najDuzina) {       // novi rekord
        najDuzina = trenutnaDuzina;
        najPocetak = trenutniPocetak;
    }
    prethodno = x;
}
```

Na test nizu:

| i | x | x > prethodno? | trenutni rast (početak, dužina) | rekord (početak, dužina) |
|---|---|---|---|---|
| 1 | 12 | ne | (1, 1) | (0, 1) |
| 2–6 | 15, 21, 30, 31, 44 | da | (1, 2) … (1, 6) | (1, 2) … (1, 6) |
| 7 | 40 | ne | (7, 1) | (1, 6) |
| 8 | 38 | ne | (8, 1) | (1, 6) |
| 9 | −10 | ne | (9, 1) | (1, 6) |
| 10–14 | −4, 0, 3, 9, 17 | da | (9, 2) … (9, 6) | (1, 6) |
| 15 | 26 | da | (9, 7) | **(9, 7)** |
| 16 | 20 | ne | (16, 1) | (9, 7) |
| 17–22 | 22 … 41 | da | (16, 2) … (16, 7) | (9, 7) |

Na i = 22 rast od 16 dostigne dužinu 7, ali `7 > 7` nije tačno, pa ostaje početak 9: kod jednakih dužina pobjeđuje raniji.

Vrijeme se mjeri sa `std::chrono`, jer serijska verzija nema MPI. To je T₁ za računanje ubrzanja.

Paralelna verzija koristi **istu ovu petlju**, samo je svaki proces vrti na svom komadu niza (dio 5.4).

## 5. Paralelna verzija, dio po dio

### 5.1 Pokretanje

```cpp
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
```

- Svi procesi izvršavaju isti kod. Razlikuju se samo po `rank` (0 … size − 1).
- `test` je `true` ako je program pokrenut sa argumentom `test`.
- Svaki proces sam izračuna `n`, pa ga ne treba slati sa `MPI_Bcast`.

### 5.2 Početak mjerenja i blok

```cpp
MPI_Barrier(MPI_COMM_WORLD);
double t0 = MPI_Wtime();

long long a = rank * n / size;
long long b = (rank + 1) * n / size;
```

- `MPI_Barrier` čeka sve procese, pa svi počinju mjeriti vrijeme u istom trenutku.
- Blok procesa je `[a, b)`: od `a` uključeno do `b` isključeno. Prvo se množi pa dijeli, pa se blokovi razlikuju najviše za 1.

Na test nizu sa 3 procesa:

| Proces | a | b | indeksi | brojevi |
|---|---|---|---|---|
| P0 | 0 | 7 | 0–6 | 50 12 15 21 30 31 44 |
| P1 | 7 | 15 | 7–14 | 40 38 −10 −4 0 3 9 17 |
| P2 | 15 | 23 | 15–22 | 26 20 22 25 27 33 36 41 |

### 5.3 `prviPocetak`: preskakanje tuđeg repa

Pravilo: **period pripada procesu u čijem bloku počinje.** Ako niz na početku mog bloka još raste, to je nastavak (rep) perioda koji je počeo u lijevom bloku, i preskačem ga.

```cpp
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
```

- `prije` je zadnji broj lijevog susjeda. Proces ga sam izračuna, poruka nije potrebna.
- Dok je `x > prije`, niz raste preko granice, pa je to tuđi rep i `s` ide naprijed.
- Ako je cijeli blok tuđi rep, vraća `hi`, i proces u petlji ne radi ništa.

Na test nizu:

- **P0**: `s == 0`, vraća 0.
- **P1**: 40 > 44? Ne. Vraća 7.
- **P2**: 26 > 17? Da, 26 je rep perioda koji počinje na 9, pa je s = 16. Zatim 20 > 26? Ne. Vraća **16**.

### 5.4 Petlja: ista kao serijska, samo od `s`

```cpp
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
```

U odnosu na serijsku petlju (dio 4) razlike su samo tri:

1. Petlja kreće od `s`, a ne od 0.
2. `najDuzina = 0` i `najPocetak = LLONG_MAX` znače „nemam period“. Ostaju takvi samo ako je cijeli blok tuđi rep (`s == b`).
3. Nova linija `if (i >= b) break;` u `else` grani. `else` znači pad, tj. tu počinje novi period. Ako je on u tuđem bloku, nije moj, i stajem. **Dok niz raste, proces ide i preko svoje granice**, jer je taj period počeo kod njega.

Na test nizu:

| Proces | šta petlja prođe | kako stane | rekord |
|---|---|---|---|
| P0 | 50, pa 12 … 44 (indeksi 1–6) | i = 7: 40 < 44, pad u tuđem bloku, `break` | (1, 6) |
| P1 | 40, 38, pa −10 … 26 (9–15) | i = 16: 20 < 26, pad u tuđem bloku, `break` | (9, 7) |
| P2 | 20 … 41 (16–22) | kraj niza | (16, 7) |

P1 je period 9 … 15 pratio do indeksa 15, a to je blok P2. P2 je taj broj preskočio u `prviPocetak`, pa se period broji tačno jednom.

### 5.5 Spajanje rezultata

```cpp
long long duzina = 0;
MPI_Allreduce(&najDuzina, &duzina, 1, MPI_LONG_LONG, MPI_MAX, MPI_COMM_WORLD);

long long kandidat;
if (najDuzina == duzina) {
    kandidat = najPocetak;
} else {
    kandidat = LLONG_MAX;                    // nemam period te duzine
}
long long pocetak = 0;
MPI_Reduce(&kandidat, &pocetak, 1, MPI_LONG_LONG, MPI_MIN, 0, MPI_COMM_WORLD);
```

1. `MPI_Allreduce` sa `MPI_MAX` daje najveću dužinu **svim** procesima, jer je svaki treba za poređenje u sljedećem koraku.
2. Proces koji ima tu dužinu predlaže svoj početak, a ostali `LLONG_MAX` (gubi svako poređenje u MIN).
3. `MPI_Reduce` sa `MPI_MIN` daje najmanji početak procesu 0. Tako je ispunjeno pravilo „kod jednakih dužina pobjeđuje manji početak“.

Na test nizu: MAX od (6, 7, 7) je **7**. Kandidati su LLONG_MAX, 9 i 16, a MIN je **9**.

### 5.6 Vrijeme

```cpp
double mojeVrijeme = MPI_Wtime() - t0;
double Tp = 0;
MPI_Reduce(&mojeVrijeme, &Tp, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
```

Program je gotov tek kad završi najsporiji proces, pa je Tp **maksimum** vremena svih procesa.

### 5.7 Ispis

```cpp
if (rank == 0) {
    cout << "p = " << size << ", n = " << n << endl;
    cout << "Duzina = " << duzina << ", pocetak = " << pocetak << endl;
    cout << "Tp = " << Tp << " s" << endl;
}
MPI_Finalize();
```

Ispisuje samo proces 0, jer samo on ima `pocetak` i `Tp` (rezultat `MPI_Reduce`).

---

## 6. Cijeli primjer: test niz sa 3 procesa

```
indeks:  0   1  2  3  4  5  6 | 7  8   9  10 11 12 13 14 | 15 16 17 18 19 20 21 22
TEST:   50  12 15 21 30 31 44 |40 38 -10 -4  0  3  9 17 | 26 20 22 25 27 33 36 41
              P0              |           P1             |           P2
```

| Proces | s (`prviPocetak`) | najDuzina | najPocetak | kandidat |
|---|---|---|---|---|
| P0 | 0 | 6 | 1 | LLONG_MAX |
| P1 | 7 | 7 | 9 | 9 |
| P2 | 16 (26 je tuđi rep) | 7 | 16 | 16 |

Allreduce MAX daje 7, a Reduce MIN daje 9. Ispis: **Duzina = 7, pocetak = 9**. Interaktivni prikaz svakog koraka: [`docs/paralelno.html`](docs/paralelno.html).

---

## 7. Zašto je rješenje tačno

1. **Svaki period se broji tačno jednom.** Proces broji samo periode koji počinju u njegovom bloku (rep se preskače u `prviPocetak`), a svoj period prati do kraja, i preko granice bloka.
2. **Unutar bloka radi isto kao serijska verzija**, pa nalazi najduži period koji počinje u bloku.
3. **Kod jednakih dužina pobjeđuje raniji.** Unutar procesa se rekord mijenja samo strogo dužim (`>`), a između procesa `Reduce MIN` bira najmanji početak.

Provjereno: test niz daje 7 / 9 za p = 1 do 8, a prava mjerenja daju 46 / 25.000.006 za p = 1, 2, 4, 8, isto kao serijska verzija.

---

## 8. Rezultati i ubrzanje

Seed 136, n = 50.000.039. Rezultat: dužina 46, početak 25.000.006, isti u obje verzije i za svako p. Mjereno u Debug buildu na mom laptopu.

Serijska verzija: **T₁ = 1,327 s**.

| p | Tₚ | S = T₁ / Tₚ | E = S / p |
|---|---|---|---|
| 1 | 1,326 s | 1,00 | 1,00 |
| 2 | 0,633 s | 2,10 | 1,05 |
| 4 | 0,327 s | 4,05 | 1,01 |
| 8 | 0,165 s | 8,03 | 1,00 |

Ubrzanje je skoro idealno (S ≈ p, E ≈ 1): procesi rade potpuno nezavisno, a komunikacija su samo 3 kolektivne operacije na kraju, svaka sa jednim brojem. E malo iznad 1 je posljedica razlika u mjerenju vremena između pokretanja.

---

## 9. Može li bolje?

Da. Ova verzija i dalje izračuna **sva** mjerenja, samo podijeljena na p procesa. Bolji algoritam ih preskače:

- Ako je najbolji period do sada dužine L, zanimaju me samo periodi dužine L + 1 ili više.
- Od trenutnog mjesta s provjerim prozor od L + 1 mjerenja, **od kraja prema početku**. Na prvom padu znam da nijedan period koji počinje prije pada nije dovoljno dug, pa skačem na mjesto pada bez računanja mjerenja između.
- Procesi povremeno razmijene najdužu dužinu (`MPI_Allreduce` sa `MPI_MAX`), pa svi preskaču više.

Tako se izračuna samo oko 7 % mjerenja. Donja granica je oko 2 / L mjerenja (za L = 46 to je oko 4,3 %), jer u svakih L + 1 uzastopnih mjerenja treba naći bar jedan pad, a za pad trebaju dva mjerenja.

---

## 10. Pitanja i odgovori

| Pitanje | Odgovor |
|---|---|
| Zašto se podaci ne šalju? | `mjerenje(i, n, seed)` svako može izračunati za bilo koje i, a slanje 50 miliona brojeva bi trajalo duže od računanja |
| Zašto n ne šaljem sa Bcast? | `broj_mjerenja(SEED)` svaki proces izračuna sam i dobije isto |
| Zašto period pripada bloku gdje počinje? | Tako se svaki period broji tačno jednom, pa je spajanje samo MAX i MIN |
| Šta ako period prelazi granicu? | Proces kod kojeg je period počeo ga prati dalje i sam računa tuđa mjerenja. Proces desno taj rep preskoči u `prviPocetak` |
| Zašto `break` samo u `else`? | `else` je pad, tu počinje novi period. Ako je i ≥ b, taj period nije moj. Dok niz raste, nastavljam |
| Šta ako je cijeli blok tuđi rep? | `prviPocetak` vrati b, petlja se ne izvrši, proces šalje LLONG_MAX i ne utiče na rezultat |
| Šta je LLONG_MAX? | Najveći `long long`. Znači „nemam kandidata“ i gubi svako poređenje u Reduce MIN |
| Zašto Allreduce za dužinu, a Reduce za početak? | Dužinu treba svaki proces za poređenje, a početak samo proces 0 za ispis |
| Radi li za n koji nije djeljiv sa p? | Da, granice su rank·n/p, a blokovi se razlikuju najviše za 1 |
| Zašto Barrier prije mjerenja? | Da svi procesi počnu mjeriti od istog trenutka |
| Zašto MAX za vrijeme? | Program je gotov tek kad završi najsporiji proces |
| Koje MPI funkcije koristim? | `MPI_Init`, `MPI_Comm_rank`, `MPI_Comm_size`, `MPI_Barrier`, `MPI_Wtime`, `MPI_Allreduce` (MAX), `MPI_Reduce` (MIN, MAX), `MPI_Finalize` |
